#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>

namespace meshmatvec {
using U=std::uint32_t;
inline U trial;
constexpr U Count=16;
inline void Check(bool ok,unsigned line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"meshmatvec %u line %u\n",trial,line);
        std::abort();
    }
}
struct Digest {
    U bits=17;
    void Add(U v) { bits=bits*16777619u+v; }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver::Setup();
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (trial=0;trial<n;++trial) {
        U seed=trial+0x9e44e0;
        auto rand=[&](U count) { seed=seed*1664525+1013904223; return (seed>>8)%count; };
        Driver d;
        std::printf("%u",trial);
        for (U row=0;row<23;++row) {
            bool alias=row && rand(3)==0;
            U location=rand(3)==0?row:rand(row+1);
            d.InsertSet(location,alias?int(rand(row)):-1);
            U additions=rand(19);
            for (U i=0;i<additions;++i) {
                U count=d.Size(location);
                U slot=rand(3)?rand(count+1):count;
                d.Insert(location,slot,count && rand(2)?int(rand(count)):-1,rand(Count));
            }
            d.Trace();
        }
        for (U i=0;i<43;++i) {
            U source=rand(23),dest=rand(23);
            if (i%4==0) d.Swap(source,dest);
            else d.Assign(source,dest);
            d.Trace();
        }
        d.Copies(rand(23));
        d.Trace();
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace meshmatvec
