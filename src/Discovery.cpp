// SPDX-License-Identifier: GPL-3.0-or-later
// Multicast DNS service records are hints, never permission to stream.
#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif
#include "mdns.h"
#include "Discovery.h"

namespace dual {
StringArray localAddresses() {
    StringArray addresses;
    for(const auto& ip:IPAddress::getAllAddresses(false))
        if(policy::endpoint(ip.toString().toRawUTF8(),12000))addresses.addIfNotAlreadyThere(ip.toString());
    return addresses;
}
void Discovery::configure(bool active,bool receive,int port,const String& node) {
    stopThread(4000);
    {const ScopedLock g(guard);rx=receive;ownPort=port;id=node;seen.clear();}
    if(active)startThread();
}
void Discovery::found(Peer p){
    const ScopedLock g(guard);
    const auto now=Time::getMillisecondCounter();
    for(auto& x:seen)if(x.peer.id==p.id && x.peer.ip==p.ip){x={p,now};return;}
    if(seen.size()<32)seen.push_back({p,now});
}
std::vector<Peer> Discovery::list() {
    const ScopedLock g(guard);
    const auto now=Time::getMillisecondCounter();
    seen.erase(std::remove_if(seen.begin(),seen.end(),[now](auto& a){return uint32(now-a.time)>16000;}),seen.end());
    std::vector<Peer> results;
    for(const auto& x:seen)results.push_back(x.peer);
    return results;
}
static constexpr char service[]="_dualmic._udp.local.";
static void announce(int sock,const String& ip,const String& node,bool rx,int port) {
    alignas(8) unsigned char packet[1500]{};
    auto name=SystemStats::getComputerName().retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789- _").substring(0,30).trim();
    if(name.isEmpty())name=SystemStats::getOperatingSystemName().upToFirstOccurrenceOf(" ",false,false);
    auto instance=(String(rx?"rx-":"tx-")+node+"-"+name+"."+service).toStdString();
    auto host=("dm-"+node+".local.").toStdString();
    mdns_record_t ptr{},more[2]{};
    ptr.type=MDNS_RECORDTYPE_PTR;ptr.name={MDNS_STRING_CONST(service)};ptr.data.ptr.name={instance.c_str(),instance.size()};
    more[0].name=ptr.data.ptr.name;more[0].type=MDNS_RECORDTYPE_SRV;
    more[0].data.srv.name={host.c_str(),host.size()};more[0].data.srv.port=(uint16_t)port;
    more[1].name=more[0].data.srv.name;more[1].type=MDNS_RECORDTYPE_A;
    more[1].data.a.addr.sin_family=AF_INET;
    inet_pton(AF_INET,ip.toRawUTF8(),&more[1].data.a.addr.sin_addr);
    mdns_announce_multicast(sock,packet,sizeof(packet),ptr,nullptr,0,more,2);
}
void Discovery::run(){
    // Use one listener on INADDR_ANY and one announcement socket per private interface.
    auto receive=[](int, const sockaddr* address,size_t,mdns_entry_type_t entry,uint16_t,uint16_t type,
        uint16_t,uint32_t ttl,const void* data,size_t size,size_t namePos,size_t,size_t pos,size_t len,void* opaque)->int{
        if(!ttl || address->sa_family!=AF_INET || type!=MDNS_RECORDTYPE_SRV || entry==MDNS_ENTRYTYPE_QUESTION)return 0;
        auto& self=*static_cast<Discovery*>(opaque);
        char buf[256]{},dest[256]{},source[INET_ADDRSTRLEN]{};
        auto r=mdns_string_extract(data,size,&namePos,buf,sizeof(buf));
        if(!r.str || r.length>100 || !r.length) return 0;
        auto name=String::fromUTF8(r.str,(int)r.length);
        auto suffix=String(".")+service;
        if(!name.endsWithIgnoreCase(suffix) || !name.startsWith(self.rx?"tx-":"rx-"))return 0;
        auto n=name.substring(3).dropLastCharacters(suffix.length());
        auto node=n.upToFirstOccurrenceOf("-",false,false);
        if(node==self.id || node.length()!=12 || !node.containsOnly("0123456789abcdef"))return 0;
        auto srv=mdns_record_parse_srv(data,size,pos,len,dest,sizeof(dest));
        if(!inet_ntop(AF_INET,&reinterpret_cast<const sockaddr_in*>(address)->sin_addr,source,sizeof(source)))return 0;
        Peer p{n.fromFirstOccurrenceOf("-",false,false).substring(0,32),String(source),node,{},(int)srv.port};
        if(p.key() && p.name.isNotEmpty())self.found(p);
        return 0;
    };
    while(!threadShouldExit()){
        auto ips=localAddresses();
        sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(MDNS_PORT);
        int listener=mdns_socket_open_ipv4(&a);
        std::vector<std::pair<int,String>> sockets;
        for(auto ip:ips){
            inet_pton(AF_INET,ip.toRawUTF8(),&a.sin_addr);
            int s=mdns_socket_open_ipv4(&a);
            if(s>=0)sockets.emplace_back(s,ip);
        }
        for(int tick=0;tick<120 && !threadShouldExit();++tick) {
            if(tick%40==0) for(const auto& p:sockets)announce(p.first,p.second,id,rx,ownPort);
            auto poll=[&](int s) {
                if(s<0)return;
                alignas(8) unsigned char packet[8192]{};
                for(int n=0;n<20 && mdns_socket_listen(s,packet,sizeof(packet),receive,this);++n){}
            };
            poll(listener);
            for(auto& p:sockets)poll(p.first);
            wait(100);
        }
        if(listener>=0)mdns_socket_close(listener);
        for(auto& p:sockets)mdns_socket_close(p.first);
    }
}
}

