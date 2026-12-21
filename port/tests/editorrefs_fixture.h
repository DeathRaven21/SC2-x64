#pragma once
#include "aniresource_fixture.h"
#include <algorithm>

namespace editorrefs {
using anires::Check;
using anires::U;
template<class Driver> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):1024;
    Driver::Setup();
    for (U n=0;n<trials;++n) {
        anires::sequence=n;
        Driver d;
        std::printf("%u ",n);
        d.Reserve(n%16);
        for (U j=0;j<1+n%17;++j) {
            U at=j && (n+j)%3 ? (n+j*7)%(j+1):j;
            U source=j && n%2 ? (j*3+n)%j:~0u;
            d.Insert(at,source,(n*3+j)%11);
        }
        d.Show();
        for (U kind=0;kind<2;++kind) {
            for (U j=0;j<15;++j) d.Link(kind,(j+n)%7,(n*3+j*j)%5);
            d.Chains(kind);
            for (U j=0;j<7;++j) d.Drop(kind,(j*3+n)%7);
            d.Chains(kind);
        }
        d.Selection(1+n%11,(n/11)%3);
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace editorrefs
