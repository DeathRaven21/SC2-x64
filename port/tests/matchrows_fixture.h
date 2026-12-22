#pragma once
#include "customaioptions_fixture.h"

namespace matchrows {
using namespace customaioptions;
struct Case {
    U i;
    U Size() const { return i%23; }
    U Key(U n) const {
        if (n==0 && (i&1)) return 0x80000000u;
        if (n==1 && (i&2)) return 0x7fffffffu;
        if (i%3==0) return n-9;
        if (i%3==1) return 11-n;
        return (i+13*n)%17-8;
    }
    U Value(U n) const { return (i+n)%7; }
    U Hint(U n,U size) const { return (i*31+n*17)%(size+1); }
};
inline void Row(U key,U p,U q,const std::string& name) {
    std::printf(" %08x:%u,%u",key,p,q);Text(name);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Case t{i};
        std::printf("%u",i);
        Probe p(i);
        for (U j=0;j<t.Size();++j) {
            U n=t.Value(j);
            p.Put(t.Key(j),n,(n+3)%7,Item(i+j),t.Hint(j,p.Size()),j%3);
        }
        p.Dump();
        U begin=t.Hint(7,p.Size()),end=t.Hint(3,p.Size());
        if (end<begin) std::swap(begin,end);
        p.Erase(begin,end);
        p.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace matchrows