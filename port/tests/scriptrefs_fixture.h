#pragma once
#include "aniresource_fixture.h"

namespace scriptrefs {
using anires::Check;
using anires::U;
inline constexpr char table[]=
    "assert(meta.__index==meta and type(meta.__gc)=='function') "
    "assert(not gc or gc==meta.__gc) gc=meta.__gc meta=nil";
inline constexpr char instance[]=
    "calls=0 instance={OnDestroy=function(self) assert(self==instance) calls=calls+1 end}";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):256;
    for (U n=0;n<count;++n) {
        anires::sequence=n;
        Driver d;
        std::printf("%u ",n);
        for (U i=0;i<3;++i) d.Create(i);
        U first=n%3,next=(first+1+n/3%2)%3;
        for (U i:{first,next,3-first-next}) d.Release(i);
        d.DropTask(n&1);
        std::puts("");
    }
    return 0;
}
} // namespace scriptrefs
