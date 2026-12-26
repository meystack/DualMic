// SPDX-License-Identifier: GPL-3.0-or-later
#import <Cocoa/Cocoa.h>
#import <ServiceManagement/ServiceManagement.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include "JuceHeader.h"
#include "DeskPeer.h"
#include "MicShell.h"
namespace dual {
void prepareMacPanel(ComponentPeer* peer) {
    if (!peer) return;
    NSView* view=(__bridge NSView*)peer->getNativeHandle();
    NSWindow* panel=view.window;
    // Bring the agent's window to the user's current desktop, even if it was
    // previously hidden on another Space. Do not make it permanently floating.
    if (!(panel.collectionBehavior & NSWindowCollectionBehaviorCanJoinAllSpaces))
        panel.collectionBehavior |= NSWindowCollectionBehaviorMoveToActiveSpace;
    [NSApp unhide:nil];
    juce::Process::makeForegroundProcess();
}
void describeMacTray(void* handle, const String& text) {
    NSStatusItem* item=(__bridge NSStatusItem*)handle;
    item.button.toolTip=[NSString stringWithUTF8String:text.toRawUTF8()];
    [item.button setAccessibilityLabel:@"DualMic"];
}
bool Startup::enabled() {
    if (@available(macOS 13.0,*)) return SMAppService.mainAppService.status==SMAppServiceStatusEnabled;
    return false;
}
bool Startup::change(bool on) {
    if (@available(macOS 13.0,*)) {
        NSError* error=nil;
        auto* app=SMAppService.mainAppService;
        if(on && app.status==SMAppServiceStatusRequiresApproval) {
            [SMAppService openSystemSettingsLoginItems];return false;
        }
        if(on)return [app registerAndReturnError:&error];
        return [app unregisterAndReturnError:&error];
    }
    return false;
}
// Match an on-link IPv4 peer only. Run without a shell, on a worker thread.
String hardware(const String& ip){
    in_addr peer{};
    if(!policy::endpoint(ip.toRawUTF8(),12000)||inet_pton(AF_INET,ip.toRawUTF8(),&peer)!=1)return {};
    ifaddrs* network=nullptr;
    if(getifaddrs(&network)!=0)return {};
    bool onLink=false;
    for(auto* it=network;it;it=it->ifa_next){
        if(!it->ifa_addr || !it->ifa_netmask || it->ifa_addr->sa_family!=AF_INET)continue;
        auto me=reinterpret_cast<sockaddr_in*>(it->ifa_addr)->sin_addr.s_addr;
        auto mask=reinterpret_cast<sockaddr_in*>(it->ifa_netmask)->sin_addr.s_addr;
        if(mask && me!=peer.s_addr && ((me^peer.s_addr)&mask)==0){onLink=true;break;}
    }
    freeifaddrs(network);
    if(!onLink)return {};
    for(int attempt=0;attempt<2;++attempt) {
        ChildProcess arp;
        if(!arp.start(StringArray{"/usr/sbin/arp","-n",ip}))return {};
        const auto reply=arp.readAllProcessOutput();
        auto value=reply.fromFirstOccurrenceOf(" at ",false,false).upToFirstOccurrenceOf(" ",false,false);
        auto parts=StringArray::fromTokens(value,":","");
        if(parts.size()==6) {
            String mac;
            for(auto s:parts){
                if(s.isEmpty()||s.length()>2||!s.containsOnly("0123456789abcdefABCDEF"))return {};
                mac+=s.paddedLeft('0',2);
            }
            return mac.toUpperCase();
        }
        if(!attempt){
            ChildProcess probe;
            if(probe.start(StringArray{"/sbin/ping","-n","-c","1","-W","750",ip}))
                if(!probe.waitForProcessToFinish(1300))probe.kill();
        }
    }
    return {};
}
}

