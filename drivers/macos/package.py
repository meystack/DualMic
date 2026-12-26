#!/usr/bin/env python3
"""Build a single local macOS installer without installing or running any payload."""
# SPDX-License-Identifier: GPL-3.0-only
import argparse
import hashlib
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import tempfile

from prepare import ROOT, HERE, DRIVER_ID, driver_code, driver_info

APP_ID = "io.github.meystack.dualmic"
PKG_ID = APP_ID + ".installer"
APP = Path("Applications/DualMic.app")
DRIVER = Path("Library/Audio/Plug-Ins/HAL/DualMic.driver")
BUILD = ROOT / "build-mac"
OUTPUT = ROOT / "dist/DualMic-macOS.pkg"


def run(*args):
    print("+", *args, flush=True)
    subprocess.run(args, check=True)


def read_plist(path):
    return plistlib.loads(path.read_bytes())


def save_plist(path, data):
    path.write_bytes(plistlib.dumps(data))


def make_driver(bundle, icon, archs):
    contents = bundle / "Contents"
    binary = contents / "MacOS/DualMic"
    binary.parent.mkdir(parents=True)
    (contents / "Resources").mkdir()
    save_plist(contents / "Info.plist", driver_info())
    shutil.copy2(icon, contents / "Resources/DualMic.icns")
    source = BUILD / "DualMicHAL.c"
    source.write_text(driver_code(), encoding="utf8")
    flags = [item for arch in archs for item in ("-arch", arch)]
    # Test the generated driver on the host CPU, including when building a universal package.
    test = BUILD / "hal-test"
    run("xcrun", "--sdk", "macosx", "clang", "-std=gnu11", "-fblocks", "-I", HERE, "-I", BUILD,
        ROOT / "tests/mac_driver.c", "-framework", "CoreFoundation", "-framework", "CoreAudio",
        "-framework", "Accelerate", "-o", test)
    run(test)
    run("xcrun", "--sdk", "macosx", "clang", "-std=gnu11", "-fblocks", "-O2",
        "-mmacosx-version-min=13.0", *flags, "-bundle", "-I", HERE, source,
        "-framework", "CoreFoundation", "-framework", "CoreAudio", "-framework", "Accelerate",
        "-Wl,-exported_symbol,_DualMic_Create", "-o", binary)


def verify(bundle, expected_id, archs):
    contents = bundle / "Contents"
    info = read_plist(contents / "Info.plist")
    if info["CFBundleIdentifier"] != expected_id:
        raise RuntimeError(f"Unexpected bundle identifier in {bundle}")
    if expected_id == APP_ID:
        if not (info.get("LSUIElement") and info.get("NSMicrophoneUsageDescription")
                and info.get("NSLocalNetworkUsageDescription")
                and "_dualmic._udp" in info.get("NSBonjourServices", [])):
            raise RuntimeError("Missing menu bar or privacy keys")
    elif info != driver_info():
        raise RuntimeError("Unexpected HAL factory metadata")
    executable = contents / "MacOS" / info["CFBundleExecutable"]
    actual = subprocess.check_output(["lipo", "-archs", executable], text=True).split()
    if not set(archs).issubset(actual) or not os.access(executable, os.X_OK):
        raise RuntimeError(f"Expected executable for {archs} in {bundle}, got {actual}")
    run("codesign", "--verify", "--strict", "--deep", bundle)
    print("Checked", expected_id, actual, flush=True)


def sign(bundle):
    # Ad hoc signatures are for locally compiled builds. No Apple notarization is implied.
    run("codesign", "--force", "--sign", "-", bundle)


def build(archs):
    if not archs or not set(archs) <= {"x86_64", "arm64"}:
        raise ValueError("Use arm64, x86_64 or x86_64;arm64")
    OUTPUT.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=BUILD) as scratch:
        work = Path(scratch)
        root = work / "root"
        app, driver = root / APP, root / DRIVER
        app.parent.mkdir(parents=True)
        run("ditto", BUILD / "DualMic_artefacts/Release/Standalone/DualMic.app", app)
        resources = app / "Contents/Resources"
        resources.mkdir(exist_ok=True)
        info_path = app / "Contents/Info.plist"
        info = read_plist(info_path)
        info.update(LSUIElement=True, NSBonjourServices=["_dualmic._udp"],
                    NSLocalNetworkUsageDescription="DualMic discovers devices and streams audio on your LAN.")
        save_plist(info_path, info)
        notices = resources / "Licenses"
        notices.mkdir(exist_ok=True)
        for name in ("LICENSE", "LICENSE_EXCEPTION", "NOTICE.md"):
            shutil.copy2(ROOT / name, notices / name)
        shutil.copy2(ROOT / "vendor/blackhole/LICENSE", notices / "BlackHole-LICENSE.txt")
        shutil.copy2(ROOT / "third_party/mdns/LICENSE", notices / "mdns-LICENSE.txt")
        shutil.copy2(ROOT / "docs/Mac.md", resources)
        shutil.copy2(HERE / "uninstall.sh", resources)
        icon = resources / "Icon.icns"
        if not icon.is_file():
            icon = BUILD / "DualMic_artefacts/JuceLibraryCode/Icon.icns"
        make_driver(driver, icon, archs)
        for path, bundle_id in ((driver, DRIVER_ID), (app, APP_ID)):
            sign(path)
            verify(path, bundle_id, archs)

        components = work / "components.plist"
        run("pkgbuild", "--analyze", "--root", root, components)
        records = read_plist(components)
        for record in records:
            # Never relocate an upgrade into an old backup or merge stale executables.
            record.update(BundleIsRelocatable=False, BundleOverwriteAction="upgrade")
        save_plist(components, records)
        pkg = work / "DualMic.pkg"
        run("pkgbuild", "--root", root, "--component-plist", components, "--ownership", "recommended",
            "--install-location", "/", "--identifier", PKG_ID, "--version", info["CFBundleShortVersionString"], pkg)
        expanded = work / "expanded"
        run("pkgutil", "--expand-full", pkg, expanded)
        payload = expanded / "Payload"
        verify(payload / APP, APP_ID, archs)
        verify(payload / DRIVER, DRIVER_ID, archs)
        for item in payload.rglob("*"):
            if item.is_dir() and not item.is_symlink():
                continue
            path = item.relative_to(payload)
            if (not any(path.is_relative_to(p) for p in (APP, DRIVER))
                    or "Config" in path.parts or "Logs" in path.parts or item.is_symlink()):
                raise RuntimeError(f"Unexpected package payload {path}")
        os.replace(pkg, OUTPUT)
    digest = hashlib.sha256(OUTPUT.read_bytes()).hexdigest()
    OUTPUT.with_suffix(".sha256").write_text(f"{digest}  {OUTPUT.name}\n", encoding="ascii")
    print("Verified local, unsigned installer", OUTPUT, digest)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--arch", required=True)
    build(parser.parse_args().arch.split(";"))
