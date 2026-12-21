#pragma once
#include "reconkey_fixture.h"
#include <cstdio>
#include <cstdlib>

namespace recontree {
using U=unsigned;
using reconkey::Sample;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Out(U value) { std::printf(" %x",value); }

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        Host host;
        Sample d{i};
        for (U j=0;j<d.Count();++j) host.Add(d.Id(j),d.Owner(j),d.Contact(j));
        host.Reverse(d);
        host.Links();
        auto order=d.Order();
        while (!order.empty()) {
            U k=(i*71+U(order.size())*13+5)%order.size();
            host.Unlink(k);
            host.Links();
            order.erase(order.begin()+k);
        }
        host.Contacts(d);
        for (U j=0;j<d.Size()+1;++j) {
            U prefix=((i*19+j*7)%15)<<28;
            host.Reserve(prefix);
        }
        host.ClearIds();
        std::puts("");
    }
    return 0;
}
} // namespace recontree
