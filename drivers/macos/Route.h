// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string_view>
namespace dual::macroute {
inline constexpr const char* mic = "DualMic Microphone";
inline constexpr const char* legacy = "BlackHole 2ch";
enum class Choice { integrated, blackHole, saved, missing };

// Prefer the new endpoint on first upgrade. Remember a subsequent manual rollback.
// A missing route must never implicitly play a remote microphone on the speakers.
inline Choice choose(std::string_view saved, bool migrated, bool hasMic, bool hasLegacy) {
    if (saved == mic) return hasMic ? Choice::integrated : Choice::missing;
    if (saved == legacy && migrated) return hasLegacy ? Choice::blackHole : Choice::missing;
    if (!saved.empty() && saved != legacy) return Choice::saved;
    if (hasMic) return Choice::integrated;
    return hasLegacy ? Choice::blackHole : Choice::missing;
}
}
