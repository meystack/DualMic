// SPDX-License-Identifier: GPL-3.0-or-later
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <juce_core/juce_core.h>
#include "Policy.h"
namespace dual {
juce::String hardware(const juce::String& ip) {
    IN_ADDR target{};
    if(!policy::endpoint(ip.toRawUTF8(),12000) || InetPtonA(AF_INET,ip.toRawUTF8(),&target)!=1)return {};
    MIB_IPFORWARDROW route{};
    if(GetBestRoute(target.s_addr,0,&route)!=NO_ERROR || route.dwForwardType!=MIB_IPROUTE_TYPE_DIRECT)return {};
    ULONG mac[2]={},len=6;
    if(SendARP(target.s_addr,0,mac,&len)!=NO_ERROR || len!=6)return {};
    return juce::String::toHexString(mac,6,0).toUpperCase();
}
}

