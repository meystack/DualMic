# DualMic. Run from a Visual Studio 2022 C++ desktop environment or regular PowerShell.
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $env:CMAKE_POLICY_VERSION_MINIMUM='3.5'
    cmake -S . -B build -G 'Visual Studio 17 2022' -A x64 '-DCMAKE_POLICY_VERSION_MINIMUM=3.5'
    if ($LASTEXITCODE) {throw 'CMake configuration failed'}
    cmake --build build --config Release --target DualMic_Standalone policy_tests --parallel 3
    if ($LASTEXITCODE) {throw 'Build failed'}
    ctest --test-dir build -C Release --output-on-failure
    if ($LASTEXITCODE) {throw 'Tests failed'}
    python tools/bundle.py windows
    if ($LASTEXITCODE) {throw 'Bundle failed'}
} finally {Pop-Location}

