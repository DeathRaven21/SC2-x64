#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace platoontask {
using U=std::uint32_t;
constexpr U count=9;
inline bool LiveLink(U i,U j) {
    switch (i%4) {
    case 1: return false;
    case 2: return j>=3;
    case 3: return (j+i)%4>=2;
    default: return (j+i)%3!=0;
    }
}
inline U Id(U j) { return ((j*7)%count)+0x1234; }
inline void Print(U n) { std::printf("%x,",n); }
template<class T> int Run(int argc,char** argv) {
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):512;
    T scene;
    scene.Empty();
    for (U i=0;i<n;++i) {
        Print(i);
        scene.Init(i);
        scene.Tick();
        scene.Dump();
        scene.Select(i%39);
        scene.Tick();
        scene.Dump();
        if (i%39==11) {
            for (U j=0;j<(i&1 ? 31u:4u);++j) scene.Tick();
            scene.Dump();
        }
        if (i%4==0 || i%39==11) {
            scene.Select(11);
            scene.Tick();
            scene.Dump();
            if (!(i&4)) {
                scene.Select(25);
                scene.Tick();
                scene.Dump();
            }
        }
        if (i&1) {
            scene.Resume();
            scene.Tick();
            scene.Dump();
        }
        scene.Release();
        std::puts("");
    }
    return 0;
}
} // namespace platoontask
