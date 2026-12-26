        // DualMic only. A hidden HAL endpoint does not occur in the normal device list.
        // Resolve both UIDs and expose the private output to this AudioIODeviceType only.
        const auto dualMicID = [] (CFStringRef uid)
        {
            AudioObjectPropertyAddress address { kAudioHardwarePropertyTranslateUIDToDevice,
                                                 kAudioObjectPropertyScopeGlobal, juceAudioObjectPropertyElementMain };
            AudioDeviceID id = kAudioObjectUnknown;
            UInt32 size = sizeof (id);
            if (AudioObjectGetPropertyData (kAudioObjectSystemObject, &address, sizeof (uid), &uid, &size, &id) != noErr)
                return static_cast<AudioDeviceID> (kAudioObjectUnknown);
            return id;
        };
        const auto micID = dualMicID (CFSTR ("DualMic_UID"));
        const auto linkID = dualMicID (CFSTR ("DualMic_2_UID"));
        if (micID != kAudioObjectUnknown && linkID != kAudioObjectUnknown && micID != linkID
            && inputIds.contains (micID) && getNumChannels (linkID, false) == 2
            && getNumChannels (linkID, true) == 0)
        {
            // This alias is local to DualMic. Other apps see only the microphone input.
            const auto existing = outputIds.indexOf (linkID);
            if (existing >= 0)
                outputDeviceNames.set (existing, "DualMic Microphone");
            else
            {
                outputIds.add (linkID);
                outputDeviceNames.add ("DualMic Microphone");
            }
        }
