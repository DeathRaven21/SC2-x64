#pragma once
#include "path_search.h"
#include <initializer_list>
#include <string>

namespace navdescribe {
using namespace pathsearch;
inline void Out(U x) { std::printf("%x,",x); }
inline void Text(const char* p) {
    Out(p!=nullptr);
    if (p) for (;*p;++p) std::putchar(*p=='\r'?'R':*p=='\n'?'N':*p);
    std::putchar('|');
}
struct Trial {
    static constexpr U count=12;
    U handleMask,directionMask,field[2],requested[2],n[2],key[2][count],cell[2][count];
    explicit Trial(U i) {
        U seed=0xb373d0+i*77731;
        auto next=[&]{seed=seed*1664525+1013904223;return seed;};
        handleMask=i&3;directionMask=(i>>2)&3;
        for (U k:{0u,1u}) {
            field[k]=next();
            requested[k]=i%11==3 ? ~0u:next();
            n[k]=next()%(count+1);
            for (U j=0;j<n[k];++j) {
                key[k][j]=(next()&0xffff0000u)+j;
                cell[k][j]=next();
            }
        }
    }
};
inline U OwnerKey(U i,U j) {
    if ((i&3)==0) return j%32;
    if ((i&3)==1) return 31-j%32;
    U v=(i+31*j)*0x81768231u;
    return (v^(v>>15))%32;
}
template<class T> int Run(int argc,char** argv) {
    U cases=argc>1?std::atoi(argv[1]):2048;
    for (U i=0;i<cases;++i) {
        Trial d(i);
        std::printf("%u ",i);
        T t;
        t.Describe(d);
        t.Grids();
        t.Owners(i);
        std::puts("");
    }
    return 0;
}
} // namespace navdescribe
