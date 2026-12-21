#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace orderpointers {
using U=std::uint32_t;
constexpr U slots=13;
inline void Check(bool value) { if (!value) std::abort(); }

template<class T> int Cases(int argc,char** argv) {
    T::Errors();
    U total=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<total;++i) {
        T list;
        U state=i*7919u+1u;
        list.Trace();
        for (U j=0;j<i%35;++j) {
            state=1664525u*state+1013904223u;
            U at=(j%3==0?j:(state>>4)%(j+1));
            U index=j && (state&4)?slots+1+state%j:state%(slots+1);
            list.Insert(at,index,at==j && (state&8));
            if (j==3 || j==9 || j==17) list.Trace();
        }
        list.Trace();
        list.Reset();
        list.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace orderpointers
