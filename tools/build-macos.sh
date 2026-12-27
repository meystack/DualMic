#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export CMAKE_POLICY_VERSION_MINIMUM=3.5
ARCH="${ARCH:-$(uname -m)}"
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
  -DCMAKE_OSX_ARCHITECTURES="$ARCH" -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build-mac --target DualMic_Standalone policy_tests mac_route_tests mac_process_tests --parallel "${JOBS:-2}"
ctest --test-dir build-mac --output-on-failure
python3 drivers/macos/package.py --arch "$ARCH"

