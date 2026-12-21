#pragma once
#include "entityser_fixture.h"

namespace dbcollections {
using entityser::Check;
using entityser::U;
struct Data {
    U i;
    U Groups() const { return (i*7)%5; }
    U Count() const { return (i*5)%23; }
    U Slot(U j) const { return (i+j*3)%4; }
    U Key(U j) const { return (i+j*7)*0xd31u<<20; }
    template<class Pool> void Fill(Pool&& pool,U j) const {
        const U n=(i*23+j*7)%193,turns=(i*31+j*3)%211;
        for (U k=0;k<n;++k) Check(pool.Allocate()==k);
        for (U k=0;k<n;k+=5) pool.Release(k);
        for (U k=0;k<turns;++k) {
            if (k%5 && k<n) pool.Release(k);
            pool.Update();
        }
    }
    template<class Pool> void Probe(Pool&& p) const {
        for (U k=0;k<5;++k) std::printf("%u ",p.Allocate());
        for (U k=0;k<100;++k) p.Update();
        for (U k=0;k<5;++k) std::printf("%u ",p.Allocate());
    }
};
} // namespace dbcollections
