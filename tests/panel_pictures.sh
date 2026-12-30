#!/bin/bash
# Draws the panel with each mute error text: tests/panel_pictures.sh <folder>
# Does not start the app and does not use the camera or the microphone.
set -e
[ $# -eq 1 ] || { echo "Usage: tests/panel_pictures.sh <folder>" >&2; exit 1; }
mkdir -p -- "$1"
TO="$(cd -- "$1" && pwd)"
cd "$(dirname "$0")"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
printf '#include "Bridging.h"\nextern UInt32 standInMute;\nextern int standInUnexpected;\n' > "$OUT/Pictures.h"
clang -target arm64-apple-macos13.0 -c stand_in_devices.c -o "$OUT/stand_in_devices.o"
# -e: this program starts at panel_pictures_main, not at the @main of the app.
swiftc ../gui/ObsbotApp.swift panel_pictures.swift "$OUT/stand_in_devices.o" \
  -parse-as-library -import-objc-header "$OUT/Pictures.h" -I ../gui -F ../vendor -framework VVUVCKit \
  -framework Cocoa -framework IOKit -framework AVFoundation -framework CoreMedia -framework CoreAudio \
  -target arm64-apple-macos13.0 -module-name panel_pictures \
  -Xlinker -e -Xlinker _panel_pictures_main -Xlinker -rpath -Xlinker "$PWD/../vendor" \
  -o "$OUT/panel_pictures"
# Stop before the first run if a CoreAudio call or the USB lookup has no stand-in. This does not look
# at AVFoundation, VVUVCKit or SMAppService: panel_pictures.swift starts no preview and clicks nothing.
nm -u "$OUT/panel_pictures" > "$OUT/calls"
grep -q '_IOServiceMatching$' "$OUT/calls" || { echo "Cannot read the list of calls." >&2; exit 1; }
if grep -E '_(Audio(Object|Device|Hardware)|IOServiceGetMatching|IOServiceOpen)' "$OUT/calls"; then
  echo "These device calls have no stand-in." >&2; exit 1
fi
"$OUT/panel_pictures" "$TO"
