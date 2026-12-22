#pragma once
#include "float_fixture.h"
#include <string>

namespace framequeue {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"framequeue line %d\n",line);std::abort(); }
}
inline void Show(U beat,U count,U requests,U rounds,U source,U target) {
    std::printf(" %x:%u/%u/%u/%u/%u",beat,count,requests,rounds,source,target);
}
inline const char* armyName="a new army with a long name";
inline const char* error="Null pointer in 'push_back()'";
template<class Driver> int Cases(int argc,char** argv) {
    Driver::CheckError();
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Driver d;
        U beat=i%3 ? 0xf0000000u+i*37:i%161;
        for (U age:{0u,1u,2u,62u,126u,127u,128u,129u,0x80000000u,~0u})
            d.History(beat,age);
        U pushed=0,popped=0;
        auto push=[&] { d.Push(beat+pushed);++pushed; };
        auto pop=[&] {
            Check(d.Size()==pushed-popped);
            d.Pop(beat+popped);++popped;
        };
        Check(!d.Size());
        for (U j=0;j<i%55;++j) push();
        for (U j=0;j<i%17 && popped<pushed;++j) pop();
        for (U j=0;j<i%41;++j) {
            push();
            if (j&1) pop();
        }
        U remaining=i%4;
        while (pushed-popped>remaining) pop();
        Check(d.Size()==pushed-popped);
        std::printf(" [%u]\n",d.Size());
    }
    return 0;
}
} // namespace framequeue
