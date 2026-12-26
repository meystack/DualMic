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
