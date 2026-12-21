#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>

namespace skirmcount {
using U=std::uint32_t;
constexpr const char* keys[]{"shared","other","ALPHA","alpha","Another shared and long label",
                              "abc","", "Alpha","z","one","two","three","four","five","A","AZ"};
inline void Show(const char* name,int value) { std::printf("[%s]=%d ",name,value); }
template<class T> int Run(int argc,char** argv) {
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):512;
    T scene;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        scene.Switch((i&3)!=2,keys[((i*7)^((i*i)>>3))%16]);
        switch ((i+8)%11) {
        case 0: case 4: scene.Add(); break;
        case 1: case 2: case 8: scene.Remove(); break;
        case 3: scene.Assign(true); break;
        case 5: scene.Release(false); break;
        case 6: scene.Release(true); break;
        case 7: scene.Assign(false); break;
        case 9: scene.Destroy(false); break;
        case 10: scene.Assign(true); scene.Destroy(true); break;
        }
        scene.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace skirmcount
