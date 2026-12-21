#pragma once
#include "float_fixture.h"
#include <cstdlib>

namespace projshell {
using U=std::uint32_t;
inline void Check(bool v,int line=__builtin_LINE()) {
    if (!v) { std::fprintf(stderr,"projectile shell line %d\n",line);std::abort(); }
}
template<class D> int Cases(int argc,char** argv) {
    D driver;
    U count=argc>1?U(std::strtoul(argv[1],nullptr,10)):512;
    for (U i=0;i<count;++i) driver.Step(i);
    return 0;
}
inline void Print(U key,bool army,bool bp,bool launcher,bool hit,bool flag,U velocity,
                  U type,bool entity,U pos,U bone,U mobile) {
    std::printf("%u %d%d%d%d%d %08x %u %d %08x %08x %u\n",
                key,army,bp,launcher,hit,flag,velocity,type,entity,pos,bone,mobile);
}
} // namespace projshell
