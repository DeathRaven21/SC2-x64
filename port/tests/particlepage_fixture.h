#pragma once
#include "particle_stream_fixture.h"

namespace pagetest {
using namespace streamtest;

struct Record {
    float values[28];
    U texture[2];
};
struct Case {
    U seed,capacity;
    float time;
    std::vector<Record> first,second;
    Case(Random& r,U i) : seed(i),capacity(1+r.Next()%99),time(r.Value()/11) {
        if (!i) return;
        auto fill=[&](auto& list,U n) {
            list.resize(n);
            for (auto& p:list) {
                for (float& v:p.values) v=r.Value();
                p.texture[0]=r.Next()%5;
                p.texture[1]=r.Next()%5;
                for (U j=10;j<=15;++j) p.values[j]=float(int(r.Next()%23)-6)*0.75f;
                if (r.Next()%4==0) p.values[0]=0;
                if (r.Next()%6==0) p.values[11]=-0.0f;
                if (i%9==0) {
                    U snan=0x7f800035u;
                    std::memcpy(p.values+(r.Next()%28),&snan,4);
                }
                if (i%15==0) p.values[10]=p.values[12]=p.values[13]=-2.0f;
            }
        };
        if (i%31==0) {
            capacity=800;
            fill(first,600); fill(second,300);
        } else {
            fill(first,r.Next()%36);
            fill(second,r.Next()%130);
        }
    }
};

inline void State(U first,U written,const void* data,U next) {
    std::printf("N%u/%u/%u/%08x ",first,written,next,Hash(data,written*8));
}
inline void Remaining(U count,const void* data) {
    std::printf("R%u/%08x ",count,count ? Hash(data,80) : 0);
}
inline void Advance(bool expired,U first) { std::printf("X%u/%u ",expired,first); }
void ParticleTest(const Case&);
void TrailTest(const Case&);
inline int Run(int argc,char** argv) {
    Random r{0x4bff10};
    int n=argc>1 ? std::atoi(argv[1]) : 512;
    for (int i=0;i<n;++i) {
        Begin(i);
        Case c(r,i);
        ParticleTest(c);
        TrailTest(c);
        Require(!active);
        std::puts("");
    }
    return 0;
}
} // namespace pagetest
