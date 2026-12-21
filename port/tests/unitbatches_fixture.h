#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace unitbatches {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }

struct alignas(16) Matrix { U rows[12]; };
inline std::vector<Matrix> palette;
inline void Matrices(const Matrix* p,U registers) {
    Check(registers>0 && registers<=216 && registers%3==0);
    auto start=p-palette.data();
    Check(start>=0 && size_t(start)+registers/3<=palette.size());
    std::printf("m%u,%u,%u,%u ",U(start),registers,p->rows[0],p[registers/3-1].rows[11]);
}
inline void Stream(U slot,U id,U n,U first) {
    std::printf("s%u,%u,%u,%u ",slot,id,n,first);
}
inline void Indexed(U topology,U low,U vertices,U indices,U first,U base) {
    std::printf("d%u,%u,%u,%u,%u,%u ",topology,low,vertices,indices,first,base);
}

struct Case {
    U count,limit,bones,skin,slot,uv,section,first,indices,low,vertices,total;
    explicit Case(U n) {
        auto next=[x=n^0x9edf10u]() mutable {return x=x*1664525u+1013904223u;};
        skin=n&1;
        bones=1+next()%72;
        limit=1+next()%(72/(skin?bones:1));
        slot=next()%6;
        section=next()%7;
        uv=n%3;
        count=next()%(limit*5+1);
        if (n%17==1) count=limit;
        if (n%17==2) count=limit+1;
        first=next()%16000;
        indices=n&2?0:3*(next()%1000);
        low=next()%7900;
        vertices=next()%24576;
        total=3*(1+next()%9000);
        palette.resize(std::max(1u,count*(skin?bones:1)));
        for (auto& mat:palette) for (U& lane:mat.rows) lane=next();
    }
};
template<class F> int Run(int argc,char** argv,F test) {
    U count=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        Case t(i);
        std::printf("%u ",i);
        test(t);
        std::putchar('\n');
    }
    return 0;
}
} // namespace unitbatches