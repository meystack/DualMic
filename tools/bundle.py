"""Stage only allowlisted public files. A working Config/ or Logs/ must never ship."""
import argparse
import hashlib
import os
import pathlib
import platform as host
import sys
import shutil
import subprocess
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
out = ROOT / "dist"
out.mkdir(exist_ok=True)
parser = argparse.ArgumentParser()
parser.add_argument("platform", choices=["windows", "macos"])
windows = parser.parse_args().platform == "windows"
if not windows:
    subprocess.run([sys.executable, ROOT / "drivers/macos/package.py",
                    "--arch", os.environ.get("ARCH") or host.machine()], check=True)
    sys.exit(0)
platform = "Windows-x64"
folder = ROOT / "build" / "DualMic_artefacts/Release/Standalone"
output = out / ("DualMic-" + platform + ".zip")
with tempfile.TemporaryDirectory() as tmp:
    base = pathlib.Path(tmp) / "DualMic"
    base.mkdir()
    for name in ["LICENSE", "LICENSE_EXCEPTION", "NOTICE.md", "docs/Quickstart.md"]:
        shutil.copy2(ROOT / name, base)
    shutil.copy2(folder / "DualMic.exe", base)
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=8) as z:
        for item in sorted(base.iterdir()):
            z.write(item, "DualMic/" + item.name)
with zipfile.ZipFile(output) as z:
    if z.testzip() or any("/Config/" in p or "/Logs/" in p for p in z.namelist()):
        raise SystemExit("Check ZIP integrity and privacy")
digest = hashlib.sha256(output.read_bytes()).hexdigest()
output.with_suffix(".sha256").write_text(digest + "  " + output.name + "\n", encoding="ascii")
print(output, digest)

