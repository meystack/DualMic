#!/bin/bash
# Read-only check for an already installed DualMic package.
set -euo pipefail
cd "$(dirname "$0")/.."
for bundle in /Applications/DualMic.app /Library/Audio/Plug-Ins/HAL/DualMic.driver; do
    codesign --verify --strict --deep "$bundle"
done
pkgutil --pkg-info io.github.meystack.dualmic.installer
mkdir -p build-mac
xcrun --sdk macosx clang -std=c11 -mmacosx-version-min=13.0 drivers/macos/probe.c \
  -framework CoreAudio -framework CoreFoundation -o build-mac/dualmic-probe
build-mac/dualmic-probe
