#pragma once
#include "gsmreceive_fixture.h"

namespace gsmnettest {
using gsmreceive::U;
using gsmreceive::Check;
struct Trial {
    U i;
    U Count() const {
        constexpr U cases[]={0,1,2,3,4,5,8,16,24,31,43,64};
        return cases[i%12];
    }
    U Id(U n) const { return 0x9e3779b9u*n ^ (i<24?~0u:gsmreceive::Bits(i,291)); }
};
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        Host host(Trial{i});
        host.Broadcast();
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmnettest
