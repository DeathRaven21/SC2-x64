#pragma once
#include "gsmplayer_fixture.h"
#include <algorithm>
#include <numeric>
#include <vector>

namespace gsmtrees {
using anires::Check;
using anires::U;
using gsmplayer::Bits;
constexpr U maxPeers=28;

struct Trial {
    U i;
    U Count() const { return i%(maxPeers+1); }
    std::vector<U> Order(U seed=0) const {
        std::vector<U> order(Count());
        std::iota(order.begin(),order.end(),0u);
        switch ((i+seed)%4) {
        case 0: break;
        case 1: std::reverse(order.begin(),order.end()); break;
        default:
            for (U j=Count();j>1;--j)
                std::swap(order[j-1],order[Bits(i+seed,j)%j]);
        }
        return order;
    }
    U Key(U n) const {
        switch (i%5) {
        case 0: return n;
        case 1: return ~n;
        case 2: return 0x7ffffff8u+n;
        case 3: return n*0x9e3779b9u;
        default: return n*0x10001u+Bits(i,19);
        }
    }
};

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        { Host host; host.Test(Trial{i}); }
        std::puts("");
    }
    return 0;
}
} // namespace gsmtrees
