#pragma once
#include "float_fixture.h"

namespace aispeed {
using U=uint32_t;
struct State {
    U flags,value50,value6c;
};

template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])) : 1024;
    floats::Random random{0x6611b0};
    for (U i=0;i<n;++i) {
        Driver nav;
        State before{i&255,random.Next(),random.Next()};
        nav.Init(i&1,(i%7)!=0,i%3,before);
        std::printf("%u %u %u ",i,nav.Status(),nav.Through());
        for (U pass=0;pass<3;++pass) {
            nav.Set(((i>>1)+pass)&1);
            std::printf("%u ",nav.Through());
            floats::Print(nav.Values());
        }
        std::puts("");
    }
    return 0;
}
} // namespace aispeed
