// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_core/juce_core.h>

namespace dual::detail {
struct ProbeResult {
    bool completed = false;
    juce::String output;
};

inline ProbeResult runMacProbe(const juce::StringArray& arguments, int timeoutMs) {
    juce::ChildProcess process;
    if (!process.start(arguments)) return {};
    // arp for a single address and a one-packet ping have small, bounded output.
    // Waiting first also bounds probes that close stdout but keep running.
    if (!process.waitForProcessToFinish(timeoutMs)) {
        process.kill();
        // kill() alone does not reap a POSIX child. Keep ownership until waitpid
        // has observed its exit, including a race where it exited before kill.
        process.waitForProcessToFinish(-1);
        return {};
    }
    return {true, process.readAllProcessOutput()};
}
}
