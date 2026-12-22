#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wldtextures {
using U=std::uint32_t;
inline void Require(bool condition,unsigned line=__builtin_LINE()) {
    if (!condition) {
        std::fprintf(stderr,"wldtextures at %u\n",line);
        std::abort();
    }
}

inline U trial,clockTick,requests;
inline U Request(const char* name) {
    std::printf("[%s]",name);
    U index=requests++;
    return (trial+index)%9 ? 1+clockTick+(index*trial+trial)%5 : 0;
}

inline void Advance(U ms) {
    Require(ms==33 && clockTick<20);
    std::printf(" +%u",ms);
    ++clockTick;
}

inline std::vector<std::string> Paths(U count) {
    static const std::string names[]{
        "","\t"," \t\n\r ","  /texture/abc.dds ","/texture/abc.dds","Z","a","B",
        "/textures/environment/defaultenvcube.dds","/Textures/Environment/defaultenvcube.dds",
        std::string("A\0ignored",9),"/texture/abc.dds","abc"," \v\f "
    };
    std::vector<std::string> paths;
    U seed=0xa7f5a0+trial;
    for (U i=0;i<count;++i) {
        seed=1664525*seed+1013904223;
        paths.push_back(names[(seed>>12)%(sizeof(names)/sizeof(*names))]);
    }
    return paths;
}

template<class Driver>
int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        requests=clockTick=0;
        Driver host;
        host.Load(Paths(trial%89),true);
        host.Load(Paths((trial*13)%31),false);
        host.Load({},true);
        std::printf(" done %u %u\n",requests,clockTick);
    }
    return 0;
}
} // namespace wldtextures
