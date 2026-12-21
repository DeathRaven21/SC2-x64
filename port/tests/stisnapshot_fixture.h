#pragma once
#include "stisound_fixture.h"
#include <array>

namespace snaps {
using sticmd::U;
using sticmd::Value;
using sticmd::Check;
using sticmd::Show;
using sticmd::Payload;
using Counts=std::array<U,6>;

inline std::string Name(U i) { return sounds::Name(i)+"\n"+sounds::Name(i+3); }
inline U Key(U i,U slot) { return Value(i+slot,slot*5); }

template<class Driver> void Cases(U n) {
    for (U i=0;i<n;++i) {
        Driver d;
        Counts used{},growth{};
        d.CountsAndCapacity();
        for (U k=0;k<6;++k) {
            used[k]=i==0 ? 0 : 1+((Value(i,k)>>16)%3);
            growth[k]=used[k]+1+((Value(i,k)>>24)%6);
        }
        d.Reserve(used);
        d.CountsAndCapacity();
        d.Fill(i,used);
        d.CountsAndCapacity();
        d.Reserve(growth);
        d.CountsAndCapacity();
        d.Reserve(used);
        d.CountsAndCapacity();
        d.Trace(i);
        std::putchar('\n');
    }
}
} // namespace snaps
