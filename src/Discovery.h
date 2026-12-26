// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <juce_core/juce_core.h>
#include "Policy.h"
namespace dual {
using namespace juce;
struct Peer {
    String name,ip,id,mac;
    int port=12000;
    policy::Key key()const {return policy::endpoint(ip.toRawUTF8(),port);}
    String display()const {return ip+":"+String(port);}
};
String hardware(const String&);
StringArray localAddresses();
class Discovery: public Thread {
public:
    Discovery():Thread("DualMic DNS-SD"){}
    ~Discovery() override {stopThread(4000);}
    void configure(bool active,bool receive,int port,const String& node);
    std::vector<Peer> list();
    void run() override;
private:
    CriticalSection guard;
    struct Seen {Peer peer;uint32 time;};
    std::vector<Seen> seen;
    bool rx=false;
    int ownPort=12000;
    String id;
    void found(Peer);
};
class Neighbour: public Thread {
    CriticalSection lock;
    Peer current, matched;
    int generation=0;
public:
    Neighbour():Thread("DualMic LAN identity") {}
    ~Neighbour() override {stopThread(8000);}
    void check(Peer p) { const ScopedLock g(lock);current=p;matched={};++generation;notify(); }
    Peer result() {const ScopedLock g(lock);return matched;}
    void run() override {
        while(!threadShouldExit()){
            Peer p;int version;
            {const ScopedLock g(lock);p=current;version=generation;}
            if(p.key()) p.mac=hardware(p.ip);
            {const ScopedLock g(lock);if(version==generation)matched=p;}
            wait(5000);
        }
    }
};
}

