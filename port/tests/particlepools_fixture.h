#pragma once
#include "particle_stream_fixture.h"
#include <functional>

namespace pooltest {
using namespace streamtest;

template<class Pools> void Test(Pools& pools,U seed,Random& random) {
    pools.State();
    Require(!pools.Acquire(false) && !pools.Trail());
    pools.ResetCache();
    pools.Initialize();
    pools.Initialize();
    pools.State();
    using Particle=decltype(pools.Acquire(true));
    using Trail=decltype(pools.Trail());
    std::vector<Particle> leased;
    std::vector<Trail> trails;
    // Include both fallback directions and the exhausted pool.
    U n=seed%3==0 ? 450 : random.Next()%451;
    U k=seed%4==0 ? 100 : random.Next()%101;
    U capacities=0;
    for (U i=0;i<n;++i) {
        bool prefer=seed%3==0 ? (seed&1)!=0 : (random.Next()%5==0);
        Particle p=pools.Acquire(prefer);
        Require(p);
        leased.push_back(p);
        capacities=capacities*65599u+pools.Capacity(p);
    }
    if (n==450) Require(!pools.Acquire(true) && !pools.Acquire(false));
    for (U i=0;i<k;++i) {
        Trail t=pools.Trail();
        Require(t && (!i || std::less<Trail>{}(trails.back(),t)));
        trails.push_back(t);
    }
    if (k==100) Require(!pools.Trail());
    Print(capacities);
    pools.State();
    if (!leased.empty()) {
        auto p=leased.front();
        pools.Draw(p);
        pools.Draw(p);
        pools.ResetCache();
        pools.Draw(p);
        std::rotate(leased.begin(),leased.begin()+(random.Next()%n),leased.end());
    }
    for (auto p:leased) pools.Release(p);
    if (n==450) {
        // Each particle size class is FIFO, independent of the other class.
        for (auto p:leased) Require(pools.Acquire(pools.Capacity(p)>100)==p);
        for (auto p:leased) pools.Release(p);
    }
    for (auto it=trails.rbegin();it!=trails.rend();++it) pools.ReleaseTrail(*it);
    if (!trails.empty()) pools.ReleaseTrail(trails.back());
    for (auto p:trails) Require(pools.Trail()==p);
    for (auto p:trails) pools.ReleaseTrail(p);
    pools.State();
    pools.Clear();
    pools.State();
    std::puts("");
}

template<class Pools> int Run(int argc,char** argv) {
    Random random{0x4bf410};
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    Pools pools;
    for (int i=0;i<n;++i) Test(pools,i,random);
    return 0;
}
} // namespace pooltest
