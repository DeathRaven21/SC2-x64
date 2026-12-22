#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace scenedefaults {
using U=std::uint32_t;
inline void Check(bool condition,int line=__builtin_LINE()) {
    if (!condition) {std::fprintf(stderr,"scene default %d\n",line);std::abort();}
}
struct Trial {
    U i;
    U Kind() const { return i%3; }
    const char* Key() const {
        constexpr const char* names[]{"","x","fifteen-letters","sixteen-letters-","a long dynamic control name"};
        return names[(i/3)%5];
    }
    bool Secondary() const { return (i/15)&1; }
};
inline void Fields(bool visible,bool skip,bool secondary,U id,int order,int slot,
                   U color,float opacity,bool localize,const char* name) {
    U bits;
    std::memcpy(&bits,&opacity,4);
    std::printf(" %d%d%d %u %d %d %x %x %d [%s]\n",visible,skip,secondary,id,order,slot,color,bits,localize,name);
}
template<class T> int Run(int argc,char** argv) {
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        T::Test(Trial{i});
    }
    return 0;
}
} // namespace scenedefaults
