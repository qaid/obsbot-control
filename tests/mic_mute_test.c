// Checks mic_mute.h against a stand-in for CoreAudio. No real device is read or changed.
#include <CoreAudio/CoreAudio.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

static OSStatus setStatus, getStatus;
static UInt32 deviceValue;      // what the device reports
static bool deviceObeys;        // does an accepted command change it?
static int readsUntilChange;    // how many reads still give the old value
static UInt32 pendingValue;
static int sleeps;
static int failures;

static void check(const char *name, bool got, bool want) {
    printf("%s  %s\n", got == want ? "ok  " : "FAIL", name);
    if (got != want) failures++;
}
// Each call must be for the mute switch on the input side of device 1.
static void checkCall(AudioObjectID d, const AudioObjectPropertyAddress *a, UInt32 size) {
    if (d != 1 || a->mSelector != kAudioDevicePropertyMute || a->mScope != kAudioObjectPropertyScopeInput
        || a->mElement != kAudioObjectPropertyElementMain || size != sizeof(UInt32)) check("the call names the mute switch", false, true);
}

static OSStatus fakeSet(AudioObjectID d, const AudioObjectPropertyAddress *a, UInt32 qs, const void *q, UInt32 s, const void *data) {
    checkCall(d, a, s);
    if (setStatus == noErr && deviceObeys) pendingValue = *(const UInt32 *)data;
    return setStatus;
}
static OSStatus fakeGet(AudioObjectID d, const AudioObjectPropertyAddress *a, UInt32 qs, const void *q, UInt32 *s, void *data) {
    checkCall(d, a, *s);
    if (readsUntilChange > 0) readsUntilChange--; else deviceValue = pendingValue;
    *(UInt32 *)data = deviceValue; // also on an error: the caller must look at the status
    return getStatus;
}
static int fakeSleep(useconds_t t) { sleeps++; return 0; }

#define AudioObjectSetPropertyData fakeSet
#define AudioObjectGetPropertyData fakeGet
#define usleep fakeSleep
#include "../mic_mute.h"

static void device(UInt32 now, bool obeys, int delay, OSStatus set, OSStatus get) {
    deviceValue = pendingValue = now;
    deviceObeys = obeys; readsUntilChange = delay; setStatus = set; getStatus = get; sleeps = 0;
}

int main(void) {
    device(0, true, 0, noErr, noErr);
    check("mute: accepted and confirmed", micSetMuted(1, true), true);
    check("mute: no wait when confirmed at once", sleeps == 0, true);
    check("the device then reads as muted", micIsMuted(1), true);

    device(0, true, 5, noErr, noErr);
    check("mute: confirmed after a delay", micSetMuted(1, true), true);

    device(0, true, 25, noErr, noErr);
    check("mute: confirmed after the last wait", micSetMuted(1, true), true);

    device(0, false, 0, noErr, noErr);
    check("mute: accepted, but the device stays on", micSetMuted(1, true), false);
    check("the wait has an end", sleeps == 25, true);

    device(0, true, 0, kAudioHardwareUnknownPropertyError, noErr);
    check("mute: refused", micSetMuted(1, true), false);

    device(1, true, 0, kAudioHardwareUnspecifiedError, noErr);
    check("mute: refused while the device reads as muted", micSetMuted(1, true), false);

    device(0, true, 0, noErr, kAudioHardwareBadDeviceError);
    check("mute: accepted, but the state cannot be read", micSetMuted(1, true), false);
    check("unmute: accepted, but the state cannot be read", micSetMuted(1, false), false);

    device(1, true, 0, noErr, kAudioHardwareBadDeviceError);
    check("a state that cannot be read is not muted", micIsMuted(1), false);

    device(1, true, 0, noErr, noErr);
    check("unmute: accepted and confirmed", micSetMuted(1, false), true);

    device(1, false, 0, noErr, noErr);
    check("unmute: accepted, but the device stays muted", micSetMuted(1, false), false);

    return failures ? 1 : 0;
}
