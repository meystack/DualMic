"""Portable checks of the pinned source transformations. No Apple SDK required."""
from pathlib import Path
import plistlib
import sys
import tempfile
import unittest

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "drivers/macos"))
import prepare


class MacSources(unittest.TestCase):
    def test_driver(self):
        source = prepare.driver_code()
        self.assertEqual(source.count("inQualifierDataSize != sizeof(CFStringRef)"), 2)
        self.assertNotIn("inQualifierDataSize == sizeof(CFStringRef)", source)
        config = (prepare.HERE / "Config.h").read_text()
        info = plistlib.loads(plistlib.dumps(prepare.driver_info()))
        self.assertIn('"'+info["CFBundleIdentifier"]+'"', config)
        factory, = info["CFPlugInTypes"][prepare.AUDIO_TYPE]
        self.assertIn("BlackHole_Create "+info["CFPlugInFactories"][factory], config)
        self.assertNotIn(factory, (prepare.BLACKHOLE.parent/"BlackHole.plist").read_text())
        for key, value in (("kDevice_HasInput",1), ("kDevice_HasOutput",0),
                           ("kDevice2_HasInput",0), ("kDevice2_HasOutput",1),
                           ("kDevice_IsHidden",0), ("kDevice2_IsHidden",1),
                           ("kSampleRates",48000), ("kNumber_Of_Channels",2)):
            self.assertIn(f"#define {key} {value}\n", config)

    def test_private_juce_copy(self):
        vendor = root / "vendor/sonobus/deps/juce"
        with self.assertRaises(ValueError):
            prepare.patch_juce(vendor)
        with tempfile.TemporaryDirectory() as work:
            file = Path(work) / prepare.JUCE_FILE
            file.parent.mkdir(parents=True)
            file.touch()
            prepare.patch_juce(Path(work))
            prepare.patch_juce(Path(work))
            result = file.read_text(encoding="utf8")
            self.assertEqual(result.count("kAudioHardwarePropertyTranslateUIDToDevice"), 1)
            for uid in ("DualMic_UID", "DualMic_2_UID"):
                self.assertIn(uid, result)
                self.assertIn(uid, (prepare.HERE/"probe.c").read_text())

    def test_no_legacy_uninstall(self):
        cleanup = (prepare.HERE/"uninstall.sh").read_text()
        self.assertNotIn("BlackHole", cleanup)
        self.assertNotIn("killall", cleanup)
        self.assertIn("/Library/Audio/Plug-Ins/HAL/DualMic.driver", cleanup)


if __name__ == "__main__":
    unittest.main()
