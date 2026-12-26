// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <string_view>
namespace policy {
using Key = std::uint64_t;
inline unsigned number(std::string_view s,unsigned max) {
    if(s.empty() || s.size()>5 || (s.size()>1 && s.front()=='0')) return 99999;
    unsigned v=0;
    for (char ch:s) { if(ch<'0'||ch>'9') return 99999;v=v*10+ch-'0'; }
    return v<=max?v:99999;
}
inline bool validPort(int p) { return p>=1024 && p<=65535 && p!=5353; }
inline Key endpoint(std::string_view address,int port) {
    if(!validPort(port)) return 0;
    std::uint32_t ip=0;
    for(int i=0;i<4;++i) {
        auto end=address.find('.');
        if((end==address.npos)!=(i==3)) return 0;
        auto value=number(address.substr(0,end),255);
        if(value>255) return 0;
        ip=ip*256+value;
        if(i<3)address.remove_prefix(end+1);
    }
    if(ip>>24!=10 && ip>>20!=0xac1 && ip>>16!=0xc0a8) return 0;
    return (Key(ip)<<16)|Key(port);
}
inline bool isAudio(std::string_view path) {
    return path=="/d" || (path.find("/aoo/sink/")==0 && path.size()>=15 && path.substr(path.size()-5)=="/data");
}
inline bool live(unsigned now,unsigned when) {return when!=0 && std::int32_t(now-when)>=-100 && std::int32_t(now-when)<1800;}
}

