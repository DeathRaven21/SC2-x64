#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace controllers {
using U=std::uint32_t;
constexpr int Count=35;
inline unsigned trial=0;
inline void Check(bool result,int line=__builtin_LINE()) {
    if (!result) { std::fprintf(stderr,"controller %u, line %d\n",trial,line); std::abort(); }
}
inline int Parent(int i) { return i ? (i-1)/2 : -1; }
inline int Initial(int i) { return 2*i+1<Count ? 2*i+1 : -1; }
inline int Active() { return 17+int(trial%18); }
inline bool Exists(int i) { return (i+trial)%7!=4; }
inline bool Initialized(int i) { return (i*3+trial)%4==0; }
inline bool Persistent(int i) { return (i+trial)%3==1; }
inline const char* Params(int i) { return (i+trial)%3==0 ? "withCue" : (i+trial)%3==1 ? "integer" : "none"; }
inline void Trace(char c,int id) { std::printf("%c%d ",c,id); }
inline void Log(const char* text) { std::printf("log(%s) ",text); }
inline void Cue(const char* text) { std::printf("cue(%s) ",text); }
template<class Visitor> void Dependencies(int i,Visitor callback) {
    if (i%4==1) return;
    callback((i+3)%Count);
    callback((i+7)%Count);
    if (i%4==2) callback((i+3)%Count);
}
template<class Visitor> void Transitions(int i,Visitor callback) {
    if (!i) {
        callback(2,1,true);
        callback(3,2,true);
        callback(4,0,false);
        callback(5,0x20000000,false);
        callback(6,(trial*11)%Count,false);
        callback(7,(trial*17)%Count,true);
        callback(2,4,false);
    } else if (i%3==0) {
        callback(1,(i+5)%Count,false);
        callback(2,i,true);
    }
}
template<class World> int Run(int argc,char** argv) {
    World world;
    U n=argc>1 ? U(std::atoi(argv[1])) : 256;
    for (trial=0;trial<n;++trial) {
        std::printf("controller %u ",trial);
        world.Begin();
        for (int id:{Active(),0,32,33,34}) {
            world.Enter(id);
            world.Enter(id);
            world.Leave(id);
        }
        for (int event:{0,1,2,3,4,5,6,7,2,3}) world.Dispatch(event);
        world.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace controllers
