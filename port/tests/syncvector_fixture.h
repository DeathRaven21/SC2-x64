#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace syncvector {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U value) { std::printf("%x,",value); }
template<class Record> Record Make(U i) {
    return {{i,~i,3*i,i^0x80000000u},{i+1,31*i,i-7,i*i},i^0x1234abcd,i%256};
}
template<class Record> void ShowRecord(const Record& r) {
    for (auto x:r.local) Show(x);
    for (auto x:r.remote) Show(x);
    Show(r.beat);Show(r.sender);
}

template<class Vector> int Cases(int argc,char** argv) {
    U cases=argc>1 ? U(std::atoi(argv[1])):512;
    for (U seed=0;seed<cases;++seed) {
        U n=seed%13,cap=n+(seed/13)%4;
        Vector v(n,cap,seed);
        v.Trace();
        Vector copy(v);
        copy.Trace();
        U pos=seed%3==0 ? 0:seed%3==1 ? n:n/2;
        U source=n && seed%5 ? (seed*7+3)%n:~0u;
        v.Insert(pos,source);
        v.Append((seed+1)%(n+1));
        v.Trace();
        v.Assign(v);
        v.Trace();
        copy.Assign(v);
        copy.Trace();
        Vector shortList(seed%4,4,seed+7);
        v.Assign(shortList);
        v.Trace();
        Vector empty(0,0,0);
        v.Assign(empty);
        v.Trace();
        std::putchar('\n');
    }
    Vector::Limits();
    return 0;
}
} // namespace syncvector
