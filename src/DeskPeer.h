// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Policy.h"
#include <atomic>
namespace DeskPeer {
inline std::atomic<policy::Key> allowed{0}, pending{0};
inline std::atomic<unsigned> lastReply{0}, lastAudio{0}, audioPackets{0}, lastReceived{0}, receivedPackets{0};
inline std::atomic<unsigned> invOut{0},invIn{0},declines{0},lastInvId{0};
inline std::atomic<bool> receiver{false};
inline juce::File storage() {
 #if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support/DualMic");
 #else
    return juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
 #endif
}
inline bool accepts(const juce::String& ip,int port) {
    auto key=allowed.load();
    return key!=0 && key==policy::endpoint(ip.toRawUTF8(),port);
}
}

