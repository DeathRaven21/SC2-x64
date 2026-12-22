#pragma once
#include "float_fixture.h"

namespace graphlist {
using U=unsigned;
using floats::Print;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"graph list check %u\n",line); std::abort(); }
}
struct Sample {
    U seed;
    U Bits(U field) const {
        U n=seed*33+field;
        return n%11?0x9e3779b9u*n:0x7f800001u+(n&0x1fffffu);
    }
    bool Command() const { return seed%3!=1; }
    bool Ghost() const { return seed%5!=2; }
    U Edges(U group) const { return (seed+group*3)%7; }
    U Link(U group,U j) const { return (seed+group+j*3)%5; }
};
template<class Host> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    Host::Setup();
    for (U i=0;i<count;++i) {
        Host h;
        U n=i%9+1,cut=(i/3)%(n+1);
        h.Start(i%7!=1);
        for (U j=0;j<n;++j) h.Add(Sample{i*9+j});
        h.Insert(0,cut,n);
        h.Insert(0,0,cut);
        h.Insert((i/6)%(n+1),0,(i/9)%(n+1));
        h.Trace();
        h.Clear();
        std::putchar('\n');
    }
    Host::Limits();
    return 0;
}
} // namespace graphlist