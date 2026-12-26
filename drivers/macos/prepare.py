"""Generate the HAL translation unit and patch only the private JUCE build copy."""
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import argparse
import plistlib

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BLACKHOLE = ROOT / 'vendor/blackhole/BlackHole/BlackHole.c'
JUCE_FILE = Path('modules/juce_audio_devices/native/juce_CoreAudio_mac.cpp')
FACTORY = 'fd90edb5-e2c6-4ba6-b4d9-e9fe2fb5ad1d'
AUDIO_TYPE = '443ABAB8-E7B3-491A-B985-BEB9187030DB'
DRIVER_ID = 'io.github.meystack.dualmic.audio'


def change(text, old, new, count=1):
    if text.count(old) != count:
        raise ValueError(f"Unexpected upstream layout near {old!r}. Check both submodules.")
    return text.replace(old, new)


def driver_code():
    src = BLACKHOLE.read_text(encoding='utf8')
    # HAL passes a CFStringRef qualifier to translate an endpoint UID. Upstream
    # rejects the correct size. This matters for the private mirrored endpoint.
    src = change(src, 'inQualifierDataSize == sizeof(CFStringRef)',
                 'inQualifierDataSize != sizeof(CFStringRef)', 2)
    src = change(src, '//\tinitialize the box name from the settings',
                 '// Initialize the name independently from the acquisition flag.\n    theSettingsData = NULL;')
    src = change(src, 'kBox_UID                            kDriver_Name "_UID"',
                 'kBox_UID                            kDriver_Name "_Box_UID"')
    for original, replacement in [
        ('"BlackHole.HostQueue"', '"io.github.meystack.dualmic.audio.host"'),
        ('CFSTR("BlackHole Box")', 'CFSTR("DualMic Audio")'),
        ('CFSTR("BlackHole")', 'CFSTR(kDriver_Name)'),
        ('CFSTR("Apple Inc.")', 'CFSTR(kManufacturer_Name)'),
        ('CFSTR("Existential Audio Inc.")', 'CFSTR(kManufacturer_Name)'),
        ('= kCanBeDefaultDevice;', '= (inObjectID == kObjectID_Device && inAddress->mScope == kAudioObjectPropertyScopeInput);'),
    ]:
        src = change(src, original, replacement)
    # The output stream and its controls belong exclusively to the second endpoint.
    owner = '*((AudioObjectID*)outData) = kObjectID_Device;'
    before, marker, after = src.partition("//\tThe stream's owner is the device object")
    if not marker:
        raise ValueError("Missing stream owner in upstream driver")
    after = change(after, owner, '*((AudioObjectID*)outData) = '
                   '(inObjectID == kObjectID_Stream_Output || inObjectID == kObjectID_Volume_Output_Master '
                   '|| inObjectID == kObjectID_Mute_Output_Master) ? kObjectID_Device2 : kObjectID_Device;', 5)
    src = before + marker + after
    # Enumerate all owned objects without overwriting the box ID.
    src = change(src, '*outDataSize = 2 * sizeof(AudioClassID);',
                 '*outDataSize = 3 * sizeof(AudioClassID);')
    start = src.index('if(theNumberItemsToFetch > (gBox_Acquired ? 2 : 1))')
    end = src.index('*outDataSize = theNumberItemsToFetch', start)
    src = src[:start] + """theNumberItemsToFetch = minimum(theNumberItemsToFetch, gBox_Acquired ? 3 : 1);
            if (theNumberItemsToFetch > 0) ((AudioObjectID*)outData)[0] = kObjectID_Box;
            if (theNumberItemsToFetch > 1) ((AudioObjectID*)outData)[1] = kObjectID_Device;
            if (theNumberItemsToFetch > 2) ((AudioObjectID*)outData)[2] = kObjectID_Device2;
            """ + src[end:]
    return ('// Modified for DualMic by meystack, 2026-12-26. GPL-3.0-only.\n'
            '#include "Config.h"\n' + src)


def driver_info():
    return dict(CFBundleIdentifier=DRIVER_ID, CFBundleExecutable='DualMic',
                CFBundleName='DualMic Audio', CFBundleShortVersionString='2.2.0',
                CFBundleVersion='220', CFBundlePackageType='BNDL',
                CFBundleInfoDictionaryVersion='6.0', CFBundleIconFile='DualMic.icns',
                CFPlugInFactories={FACTORY: 'DualMic_Create'}, CFPlugInTypes={AUDIO_TYPE: [FACTORY]})


def patch_juce(build_copy):
    upstream = ROOT / 'vendor/sonobus/deps/juce' / JUCE_FILE
    dest = build_copy / JUCE_FILE
    if not dest.is_file() or dest.samefile(upstream):
        raise ValueError('Expected a private JUCE copy in the build directory')
    marker = '        inputDeviceNames.appendNumbersToDuplicates (false, true);'
    extra = (HERE / 'HiddenOutput.inc').read_text(encoding='utf8')
    data = change(upstream.read_text(encoding='utf8'), marker, extra + '\n' + marker)
    if dest.read_text(encoding='utf8') != data:
        dest.write_text(data, encoding='utf8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('juce_copy', type=Path)
    patch_juce(parser.parse_args().juce_copy)
