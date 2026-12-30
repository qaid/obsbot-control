// Stand-ins for the device calls of macOS, for tests/panel_pictures.sh. They are linked into the
// picture program itself, so its calls to CoreAudio and to the USB lookup end here.
// The one device is an invented microphone that accepts a mute command but does not obey it.
#include <CoreAudio/CoreAudio.h>
#include <IOKit/IOKitLib.h>

UInt32 standInMute = 0;     // what the microphone reports
int standInUnexpected = 0;  // calls that these stand-ins do not know

static const AudioObjectID microphone = 7;

kern_return_t IOServiceGetMatchingServices(mach_port_t port, CFDictionaryRef matching, io_iterator_t *found) {
    if (matching) CFRelease(matching); // the real call consumes it too
    *found = 0;
    return KERN_FAILURE; // no USB device: the camera is never looked up or opened
}

Boolean AudioObjectHasProperty(AudioObjectID object, const AudioObjectPropertyAddress *address) {
    if (object == microphone && (address->mSelector == kAudioDevicePropertyVolumeScalar || address->mSelector == kAudioDevicePropertyMute)) return true;
    standInUnexpected++;
    return false;
}

OSStatus AudioObjectGetPropertyDataSize(AudioObjectID object, const AudioObjectPropertyAddress *address, UInt32 qs, const void *q, UInt32 *size) {
    if (address->mSelector == kAudioHardwarePropertyDevices) *size = sizeof(AudioObjectID);
    else if (object == microphone && address->mSelector == kAudioDevicePropertyStreamConfiguration) *size = sizeof(AudioBufferList);
    else { standInUnexpected++; return kAudioHardwareUnknownPropertyError; }
    return noErr;
}

OSStatus AudioObjectGetPropertyData(AudioObjectID object, const AudioObjectPropertyAddress *address, UInt32 qs, const void *q, UInt32 *size, void *data) {
    if (address->mSelector == kAudioHardwarePropertyDevices) *(AudioObjectID *)data = microphone;
    else if (object == microphone && address->mSelector == kAudioObjectPropertyName) *(CFStringRef *)data = CFRetain(CFSTR("OBSBOT stand-in"));
    else if (object == microphone && address->mSelector == kAudioDevicePropertyVolumeScalar) *(Float32 *)data = 0.55f;
    else if (object == microphone && address->mSelector == kAudioDevicePropertyMute) *(UInt32 *)data = standInMute;
    else { standInUnexpected++; return kAudioHardwareUnknownPropertyError; }
    return noErr;
}

OSStatus AudioObjectSetPropertyData(AudioObjectID object, const AudioObjectPropertyAddress *address, UInt32 qs, const void *q, UInt32 size, const void *data) {
    if (object == microphone && address->mSelector == kAudioDevicePropertyMute) return noErr; // accepted, but the microphone keeps its state
    standInUnexpected++;
    return kAudioHardwareUnknownPropertyError;
}

// The app listens for a change of the device list. The list never changes here.
OSStatus AudioObjectAddPropertyListenerBlock(AudioObjectID object, const AudioObjectPropertyAddress *address, dispatch_queue_t queue, AudioObjectPropertyListenerBlock block) {
    if (address->mSelector != kAudioHardwarePropertyDevices) standInUnexpected++;
    return noErr;
}

OSStatus AudioObjectRemovePropertyListenerBlock(AudioObjectID object, const AudioObjectPropertyAddress *address, dispatch_queue_t queue, AudioObjectPropertyListenerBlock block) {
    standInUnexpected++;
    return noErr;
}
