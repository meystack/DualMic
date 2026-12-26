#include "Policy.h"
#include <iostream>
#define CHECK(x) do{ if(!(x)){ std::cerr<<"failed: " #x "\n";return 1;} }while(false)
int main(){
    using namespace policy;
    CHECK(endpoint("192.168.1.20",12000)==0xc0a801142ee0ULL);
    CHECK(endpoint("192.168.1.20",15000)!=endpoint("192.168.1.20",12000));
    CHECK(endpoint("10.0.1.2",65535));CHECK(endpoint("172.31.0.1",12000));
    for(auto s:{"224.0.0.251","8.8.8.8","172.32.1.1","10.1.0.256","10.1.2","10.0.0.1.","10.0.0.+1","10.00.0.1","10..0.1","example","127.0.0.1"}) CHECK(!endpoint(s,12000));
    for(int p:{0,-1,5353,65536,80}) CHECK(!endpoint("10.0.1.2",p));
    CHECK(!isAudio("/sb/ping"));CHECK(!isAudio("/aoo/src/0/invite"));
    CHECK(isAudio("/d"));CHECK(isAudio("/aoo/sink/4/data"));
    CHECK(live(1000,1003)); CHECK(!live(1000,1230)); CHECK(!live(2000,0)); CHECK(!live(4000,1100));CHECK(live(10,0xfffffff0u));
}

