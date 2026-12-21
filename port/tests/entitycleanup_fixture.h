#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>

namespace teardown {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
constexpr const char* longName="Entity cleanup with a heap-backed statistics name";
constexpr U History=1,Collision=2,Intel=4,Scroller=8,Physics=16,Motion=32,
            Models=64,Lights=128,Pose=256,Mesh=512,Name=1024;
inline void* watched[128]{};
inline char events[64]{};
inline U n=0;
inline void Event(char id) {
    Check(n+1<sizeof events);
    events[n++]=id;
}
inline void Watch(char id,void* ptr) {
    auto i=unsigned(id);
    Check(i<128 && !watched[i] && ptr);
    watched[i]=ptr;
}
inline void Free(void* ptr) {
    if (!ptr) return;
    for (U i=0;i<128;++i) if (watched[i]==ptr) {
        Event(char(i));
        watched[i]=nullptr;
        break;
    }
    std::free(ptr);
}
struct Case {
    U mask,sensors,records,temp;
    bool unwind;
};
template<class Driver> int Run(int argc,char** argv) {
    Driver world;
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        U j=i>>1,mask=j<2 ? j*2047 : j<13 ? 1u<<(j-2) : (j*1493)&2047;
        Case c{mask,j==1 ? 511 : ((j*83)^31)&511,(j*7)%16,j%5,bool(i&1)};
        n=0;
        world.Test(c);
        for (void* p:watched) Check(!p);
        events[n]=0;
        std::printf("%u %03x %03x %s\n",i,mask,c.sensors,events);
    }
    return 0;
}
} // namespace teardown
