#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace conditionvec {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"conditionvec line %d\n",line);std::abort(); }
}
inline void Show(U n) { std::printf("%u ",n); }
inline U Value(U seed,U i) { return i%4 ? (seed*43+i*31)%87:~(seed+i); }

template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Show(i);
        Driver d(4,i),small(1,i+7),empty(0,0);
        d.Placement(i%4);
        Driver copy(d),none(empty);
        copy.Trace();
        d.Assign(d);
        d.Trace();
        d.Reserve(10+i%4);
        d.Trace();
        d.Insert(3,4,2);
        d.Trace();
        d.Insert(1,2,5);
        d.Trace();
        d.Insert(2,0,2);
        d.Insert(5,1+i%8,i%10);
        d.Trace();
        d.Erase(1,4);
        d.Erase(1,1);
        d.Trace();
        d.Reserve(21+i%3);
        d.Assign(small);
        d.Trace();
        d.Assign(copy);
        d.Trace();
        small.Assign(copy);
        small.Trace();
        d.Swap(none,i&1);
        d.Swap(d,i&1);
        d.Trace();
        none.Trace();
        none.Assign(empty);
        none.Trace();
        copy.Trace();
        std::putchar('\n');
    }
    Driver::Limits();
    return 0;
}
} // namespace conditionvec
