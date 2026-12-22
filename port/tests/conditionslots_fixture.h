#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace conditionslots {
using U=std::uint32_t;
inline void Check(bool good,int line=__builtin_LINE()) {
    if (!good) { std::fprintf(stderr,"conditionslots line %d\n",line);std::abort(); }
}
struct Trace {
    U h=1;
    void Add(U n) { h=h*16777619u+n; }
    void Token(const std::string& s,U offset) {
        Add(offset);Add(U(s.size()));
        for (unsigned char c:s) Add(c);
    }
};

template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1 ? std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host v;
        Trace out;
        U seed=i;
        auto draw=[&] { return (seed=seed*1664525u+1013904223u)>>8; };
        if (i&1) v.Reserve(32);
        U count=0;
        for (U j=0;j<12;++j) {
            U pos=j%4==0 ? count:draw()%(count+1);
            U copies=j%3==0 ? 1:draw()%7;
            U from=count && j%2 ? draw()%count:count;
            v.Insert(pos,copies,from,draw()%13);
            count+=copies;
            v.Snapshot(out);
        }
        v.Copy(out,i%3);
        std::string ids;
        if (i%7==0) ids="extraLongUnitIdentifier";
        else if (i%7==1) ids=" \t\r\n_!!";
        for (U j=0;j<i%43;++j) ids.push_back(char(9+draw()%118));
        v.Tokens(out,ids);
        std::printf("%08x\n",out.h);
    }
    Host::Limits();
    return 0;
}
} // namespace conditionslots
