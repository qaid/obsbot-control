// The microphone's mute switch, shared by the CLI (main.m) and the app (gui/Bridging.h).
// Test: tests/run.sh, with a stand-in for CoreAudio; it touches no real device.
#pragma once
#include <CoreAudio/CoreAudio.h>
#include <stdbool.h>
#include <unistd.h>

// What the device reports: true only for a readable "muted".
// A device that cannot be read, or has no mute switch, counts as not muted.
static inline bool micIsMuted(AudioObjectID device) {
    AudioObjectPropertyAddress address = { kAudioDevicePropertyMute, kAudioObjectPropertyScopeInput, kAudioObjectPropertyElementMain };
    UInt32 value = 0;
    UInt32 size = sizeof(value);
    return AudioObjectGetPropertyData(device, &address, 0, NULL, &size, &value) == noErr && value == 1;
}

// Sets the switch. True only if macOS accepts the command and the device then reports the new state.
static inline bool micSetMuted(AudioObjectID device, bool muted) {
    AudioObjectPropertyAddress address = { kAudioDevicePropertyMute, kAudioObjectPropertyScopeInput, kAudioObjectPropertyElementMain };
    UInt32 value = muted ? 1 : 0;
    if (AudioObjectSetPropertyData(device, &address, 0, NULL, sizeof(value), &value) != noErr) return false;

    // ponytail: CoreAudio may apply the change a moment later, so ask again for up to 0.5 s.
    // This blocks the caller, but only while the device does not confirm. If a slow device makes
    // that visible, listen for the property change instead.
    for (int waits = 0; ; waits++) {
        value = !muted;
        UInt32 size = sizeof(value);
        if (AudioObjectGetPropertyData(device, &address, 0, NULL, &size, &value) == noErr && value == (muted ? 1 : 0)) return true;
        if (waits == 25) return false;
        usleep(20000);
    }
}
