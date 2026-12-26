// SPDX-License-Identifier: GPL-3.0-only
// Read-only HAL check. No microphone capture, default device changes or audio restarts.
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <stdlib.h>

static AudioDeviceID resolve(CFStringRef uid) {
    AudioObjectPropertyAddress a = {kAudioHardwarePropertyTranslateUIDToDevice,
                                    kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain};
    AudioDeviceID device = kAudioObjectUnknown;
    UInt32 length = sizeof(device);
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &a, sizeof(uid), &uid, &length, &device))
        return kAudioObjectUnknown;
    return device;
}

static int channels(AudioDeviceID id, AudioObjectPropertyScope scope) {
    AudioObjectPropertyAddress a = {kAudioDevicePropertyStreamConfiguration, scope, kAudioObjectPropertyElementMain};
    UInt32 length = 0;
    if (AudioObjectGetPropertyDataSize(id,&a,0,NULL,&length)) return -1;
    if (length == 0) return 0;
    AudioBufferList* buffers = calloc(1, length);
    if (!buffers) return -1;
    int n = 0;
    if (!AudioObjectGetPropertyData(id,&a,0,NULL,&length,buffers)) {
        for (UInt32 i=0; i<buffers->mNumberBuffers; ++i) n += buffers->mBuffers[i].mNumberChannels;
    } else n = -1;
    free(buffers);
    return n;
}

static int check(AudioDeviceID id, UInt32 expectedHidden, CFStringRef name) {
    if (id == kAudioObjectUnknown) {
        fprintf(stderr, "DualMic %s UID unavailable\n", expectedHidden ? "output" : "input");
        return 1;
    }
    AudioObjectPropertyAddress a = {kAudioDevicePropertyIsHidden, kAudioObjectPropertyScopeGlobal,
                                    kAudioObjectPropertyElementMain};
    UInt32 hidden = 0, size = sizeof(hidden);
    if (AudioObjectGetPropertyData(id,&a,0,NULL,&size,&hidden)) return 1;
    a.mSelector = kAudioDevicePropertyNominalSampleRate;
    Float64 rate = 0;
    size = sizeof(rate);
    if (AudioObjectGetPropertyData(id,&a,0,NULL,&size,&rate)) return 1;
    a.mSelector = kAudioObjectPropertyName;
    CFStringRef actual = NULL;
    size = sizeof(actual);
    if (AudioObjectGetPropertyData(id,&a,0,NULL,&size,&actual) || !actual) return 1;
    int same = CFEqual(actual, name);
    CFRelease(actual);
    int input = channels(id, kAudioObjectPropertyScopeInput);
    int output = channels(id, kAudioObjectPropertyScopeOutput);
    printf("id=%u hidden=%u input=%d output=%d rate=%.0f nameMatches=%d\n",
           (unsigned)id, (unsigned)hidden, input, output, rate, same);
    return !same || hidden != expectedHidden || input != (expectedHidden ? 0 : 2)
           || output != (expectedHidden ? 2 : 0) || rate != 48000;
}

int main(void) {
    AudioDeviceID mic = resolve(CFSTR("DualMic_UID"));
    AudioDeviceID link = resolve(CFSTR("DualMic_2_UID"));
    int badInput = check(mic, 0, CFSTR("DualMic Microphone"));
    int badOutput = check(link, 1, CFSTR("DualMic Link"));
    return badInput || badOutput || mic == link;
}
