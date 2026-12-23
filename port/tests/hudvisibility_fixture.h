#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hudvisibility {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"hudvisibility check failed at %d\n",line);
        std::abort();
    }
}
enum Layer : U {
    Top,Idle,Selection,Hover,Strategic,Background,Reticle,Text,Transmission,Custom,Replay,LayerCount
};
enum Action : U {
    Build,Research,Score,Chat,Options,Saves,Goals,Select,Commands,Menu,Box,Map,
    Dialog,Movie,Replays,Refresh,Input,ActionCount
};
inline void Trace(U id,bool state) { std::printf(" %u.%u",id,state); }
inline void State(U layers,U flags,bool blocked,bool disabled,bool world,bool first,bool second) {
    std::printf(" [%x:%x:%u%u%u%u%u]",layers,flags,blocked,disabled,world,first,second);
}
struct Trial {
    U n;
    bool Controller() const { return n&1; }
    bool ReplayMode() const { return n&2; }
    bool Hidden() const { return n&4; }
    bool Attached(U i) const { return i==Background || ((n*37+11*i)%13)!=0; }
    bool Visible(U i) const { return ((n*211+1234)>>(i%10))&1; }
    bool Active(U i) const { return (n*7+i*3)%3!=0; }
    bool Requested(U i) const { return ((n*456491u+143)>>(i%21))&1; }
};
template<class Driver> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):2048;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        Trial t{U(i)};
        Driver driver{t};
        driver.Restore();
        driver.Inspect();
        driver.NIS(true);
        driver.Inspect();
        driver.NIS(false);
        driver.Inspect();
        driver.Reset();
        driver.Hide();
        driver.Inspect();
        std::puts("");
    }
    return 0;
}
} // namespace hudvisibility
