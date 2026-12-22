#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>

namespace frontlaunch {
using U=unsigned;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"frontend launch %u %d\n",trial,line);std::abort(); }
}
inline bool Prepared() { return trial%3==0; }
inline bool Existing() { return trial%3!=2; }
inline bool Reject() { return trial&4; }
inline bool Controller() { return trial&8; }
inline bool Platform() { return trial&16; }
inline bool Detach() { return trial&32; }
inline const char* Id() { return trial%5?"skirmish":"customised_synthetic_map"; }
inline const char* Scenario() { return trial%7?"fixture/map_scenario.lua":"one.lua"; }
inline const char* Name() { return Platform()?"player fixture":"Player"; }
inline U Ticks() { return trial*0x98123+0xffaaf029; }
inline void EndSession() { std::printf(" exit"); }
inline void Main(bool visible) { std::printf(" main%d",visible); }
inline void Focus() { std::printf(" focus"); }
inline void Dump(const char* title,const char* id,const char* path,U port,U size,U ticks,int selection,
                 bool flag,const char* name,U player,bool local,bool host) {
    std::printf(" %s|%s|%s:%u.%u.%x.%d.%d %s.%x.%d%d",title,id,path,port,size,ticks,selection,
                flag,name,player,local,host);
}
inline void State(bool ok,bool active,bool session,U mode,U count) {
    std::printf(" state%d%d%d.%u.%u",ok,active,session,mode,count);
}
inline void Flags(bool ended,bool pending) { std::printf(" %d%d",ended,pending); }
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Probe probe;
        probe.Start();
        probe.Event();
        probe.Event();
        std::putchar('\n');
    }
    return 0;
}
} // namespace frontlaunch
