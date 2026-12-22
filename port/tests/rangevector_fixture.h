#pragma once
#include "float_fixture.h"
#include <algorithm>
#include <stdexcept>

namespace rangevector {
using U=unsigned;
using floats::Print;
struct Ring { float x,z,minimum,maximum; };
inline void Check(bool test) { if (!test) std::abort(); }

template<class T> int Run(int argc,char** argv) {
    floats::Random random{0x9f4d30};
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        T buffer;
        for (U n=0;n<125;++n) {
            Ring r{floats::FromBits(random.Next()),floats::FromBits(random.Next()),
                   floats::FromBits(random.Next()),floats::FromBits(random.Next())};
            if (n && (random.Next()&1)) {
                U pos=(n%3)?random.Next()%n:n;
                buffer.Insert(pos,random.Next()%n);
            } else buffer.Push(r);
            Print(buffer.Capacity());
        }
        buffer.PrintAll();
        buffer.Clear();
        buffer.Clear();
        for (int j=0;j<9;++j) {
            Ring pair{random.Value(),random.Value(),random.Value(),random.Value()};
            int ticks=j%3?int(random.Next()):0;
            buffer.Push(pair);
            buffer.NoRush(j%4,pair,ticks,random.Value());
            buffer.PrintAll();
        }
        std::puts("");
    }
    T::CheckLimits();
    return 0;
}
} // namespace rangevector