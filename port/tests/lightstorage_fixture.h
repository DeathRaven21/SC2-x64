#pragma once
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>

namespace lightstorage {
using U=unsigned;
inline void Show(U v) { std::printf(" %u",v); }
inline void Check(bool value) { if (!value) std::abort(); }
template<class Host> int Cases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        Host host;
        U n=7+(trial*37)%58,seed=trial;
        std::vector<U> ids;
        for (U i=0;i<n;++i) ids.push_back(host.Allocate(i+1));
        host.Snapshot();
        for (U i=n;i>1;--i) {
            seed=1664525*seed+1013904223;
            std::swap(ids[seed%i],ids[i-1]);
        }
        for (U id:ids) host.Release(id);
        host.Snapshot();
        for (U i=0;i<(trial%n)+1;++i) Show(host.Allocate(80+i));
        host.Snapshot();
        host.Containers(trial);
        host.Finish(trial);
        std::puts("");
    }
    Host::Limits();
    return 0;
}
} // namespace lightstorage