#pragma once
#include "float_fixture.h"

namespace icontextures {
using U=std::uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random rng{0xa62b80};
    for (U i=0;i<n;++i) {
        Host slots(i%24);
        for (U j=0;j<9;++j) {
            U first=rng.Next()%(slots.Size()+1);
            if (j%3==2) slots.Erase(first,first+rng.Next()%(slots.Size()-first+1));
            else slots.Insert(first,rng.Next()%6,rng.Next()%5);
            slots.Trace();
        }
        slots.Generic();
        slots.Trace();
        slots.Insert(i%9,1+(i%3),i%5);
        slots.Generic();
        slots.Trace();
        slots.Release();
        slots.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace icontextures
