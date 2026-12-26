# DualMic notice

DualMic is an independent modification of SonoBus 1.7.2 by Jesse Chappell and contributors.
It is not an official SonoBus build. Distributed under the GNU GPL version 3.
Keep LICENSE and LICENSE_EXCEPTION. The additional application-store permission applies to
the upstream material as described there. Original source headers and third-party
licenses remain in the pinned source tree.

Upstream source is [sonosaurus/sonobus at 35f1062](https://github.com/sonosaurus/sonobus/tree/35f1062dab196b9838a4bb529c4bf6592b7f5987).
The full corresponding source and build instructions for DualMic are in
[meystack/DualMic](https://github.com/meystack/DualMic) at the exact commit shown on
the producing workflow run. Use the submodule revision recorded by that commit.
For offline distribution include the matching source archive with the binaries.

Changes made on 2026-12-26 include a new desktop UI, tray and login integration,
local discovery, peer filtering, single-peer network logic, build targets and packaging.
Modified SonoBus files live in src/SonoStandaloneFilterApp.cpp,
src/SonoStandaloneFilterWindow.h and src/SonobusPluginProcessor.cpp.

The upstream tree includes JUCE 7.0.8 in deps/juce, AOO, Opus, oscpack and ff_meters.
See their individual notices and licensing terms in vendor/sonobus/deps.
On macOS, CMake disables the unused native screen capture helper in a build-local
copy of JUCE for compatibility with the macOS 15 SDK. The submodule remains unmodified.
The bundled mDNS header is Mattias Jansson's [mdns](https://github.com/mjansson/mdns/tree/a569c4759bd47e0f2a7bfc4d4c19620445782806),
public domain, see third_party/mdns/LICENSE. No warranty. Audio is not encrypted.

## macOS virtual audio driver

The Mac installer builds a separate GPL-3.0 driver from the source of
[BlackHole v0.7.3](https://github.com/ExistentialAudio/BlackHole/tree/fd80bb03a7e64de91f95698acff67168d28ab195),
copyright © 2019–2026 Existential Audio Inc. See
[upstream terms](https://github.com/ExistentialAudio/BlackHole/blob/fd80bb03a7e64de91f95698acff67168d28ab195/LICENSE)
and vendor/blackhole/LICENSE. Preserve those notices with the source and packages.
The SonoBus exception does not extend to this driver.

DualMic modifications dated 2026-12-26 include a distinct CFPlugIn factory, identifiers,
DualMic branding, a 48 kHz stereo input and hidden output, UID qualifier and ownership
corrections, host integration in the private JUCE build copy and combined packaging.
See drivers/macos and tools/build-macos.sh. No upstream artwork, official binaries or
installers are included in the product. No endorsement by either upstream is implied.
