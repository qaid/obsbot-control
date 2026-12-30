#!/bin/bash
# Builds and runs the checks in a temporary folder. Needs no camera.
set -e
cd "$(dirname "$0")"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
clang -Wall mic_mute_test.c -o "$OUT/mic_mute_test"
"$OUT/mic_mute_test"
