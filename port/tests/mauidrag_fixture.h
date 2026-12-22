#pragma once
#include "maui_host.h"

namespace mauitest {
inline void Cancel(U id) { std::printf(" cancel%u",id); }
inline void Capture(bool active) { std::printf(" capture%d",int(active)); }
inline void Trace(U id,int key) { std::printf(" %u/%d",id,key); }
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512,seed=314159;
    Driver driver;
    for (U n=0;n<count;++n) {
        std::printf("%u",n);
        seed=1664525*seed+1013904223;
        for (U i=0;i<8;++i) {
            const U k=(seed>>(i*4))&15;
            driver.Set(k%3,int((seed>>i)&65535)-32768,k&4);
        }
        driver.Set(0,0,true);
        driver.Default(int(n*7+10));
        std::puts("");
    }
    return 0;
}
} // namespace mauitest
