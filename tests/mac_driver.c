// SPDX-License-Identifier: GPL-3.0-only
// Exercise the generated translation unit in-process, without installing it or using hardware.
#include <stdio.h>
#include <string.h>
#include "DualMicHAL.c"
#define REQUIRE(x) do { if (!(x)) { fprintf(stderr, "HAL test failed: %s\n", #x); return 1; } } while(0)

static AudioObjectID lookup(CFStringRef uid) {
    AudioObjectPropertyAddress property = { kAudioPlugInPropertyTranslateUIDToDevice,
                                            kAudioObjectPropertyScopeGlobal, kAudioObjectPropertyElementMain };
    UInt32 size = 0;
    AudioObjectID result = kAudioObjectUnknown;
    OSStatus code = BlackHole_GetPlugInPropertyData(gAudioServerPlugInDriverRef,
        kObjectID_PlugIn, 0, &property, sizeof(uid), &uid, sizeof(result), &size, &result);
    return code == noErr && size == sizeof(result) ? result : kAudioObjectUnknown;
}

int main(void) {
    AudioServerPlugInDriverRef driver = gAudioServerPlugInDriverRef;
    REQUIRE(DualMic_Create(NULL,kAudioServerPlugInTypeUUID) == driver);
    REQUIRE(lookup(CFSTR("DualMic_UID")) == kObjectID_Device);
    REQUIRE(lookup(CFSTR("DualMic_2_UID")) == kObjectID_Device2);
    REQUIRE(lookup(CFSTR("BlackHole2ch_UID")) == kAudioObjectUnknown);
    REQUIRE(kDevice_IsHidden == 0 && kDevice2_IsHidden == 1);
    REQUIRE(device_stream_list_size(kAudioObjectPropertyScopeInput,kObjectID_Device) == 1);
    REQUIRE(device_stream_list_size(kAudioObjectPropertyScopeOutput,kObjectID_Device) == 0);
    REQUIRE(device_stream_list_size(kAudioObjectPropertyScopeInput,kObjectID_Device2) == 0);
    REQUIRE(device_stream_list_size(kAudioObjectPropertyScopeOutput,kObjectID_Device2) == 1);
    REQUIRE(kNumber_Of_Channels == 2 && gDevice_SampleRate == 48000);
    REQUIRE(BlackHole_StartIO(driver,kObjectID_Device,1) == noErr);
    REQUIRE(BlackHole_StartIO(driver,kObjectID_Device2,2) == noErr);
    REQUIRE(gRingBuffer != NULL);
    Float32 input[256] = {0}, output[256] = {0};
    output[42] = 0.25f;
    output[211] = -0.5f;
    AudioServerPlugInIOCycleInfo cycle = {0};
    // Exercise both sides of a ring-buffer wrap with distinct left and right impulses.
    cycle.mOutputTime.mSampleTime = cycle.mInputTime.mSampleTime = kRing_Buffer_Frame_Size - 64;
    REQUIRE(BlackHole_DoIOOperation(driver,kObjectID_Device2,kObjectID_Stream_Output,2,
            kAudioServerPlugInIOOperationWriteMix,128,&cycle,output,NULL) == noErr);
    REQUIRE(BlackHole_DoIOOperation(driver,kObjectID_Device,kObjectID_Stream_Input,1,
            kAudioServerPlugInIOOperationReadInput,128,&cycle,input,NULL) == noErr);
    REQUIRE(memcmp(input,output,sizeof(input)) == 0);
    REQUIRE(BlackHole_StopIO(driver,kObjectID_Device2,2) == noErr);
    REQUIRE(BlackHole_StopIO(driver,kObjectID_Device,1) == noErr);
    REQUIRE(gRingBuffer == NULL);
    puts("HAL factory, UIDs, stream directions and stereo loopback passed");
    return 0;
}
