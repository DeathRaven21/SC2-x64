#pragma once
#include "aiplacement_fixture.h"
#include <vector>

namespace skirmgrid {
using namespace aiplacement;

inline void Points(const V* p,U n) {
    U hash=0;
    for (U i=0;i<n;++i)
        for (float x:{p[i].x,p[i].y,p[i].z}) hash=(hash*16777619u)^placement::Bits(x);
    std::printf(".%u.%08x",n,hash);
}

template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U i=0;i<n;++i) {
        Board b(i);
        Configure(b,i);
        b.noMass=false;
        d.Start(i,b);
        V a{b.center.x,0,b.center.z},other{3.5f,2,6.5f};
        d.Open(a,i%2);
        int jumps=int(i%7)-1;
        int step=int(i/2%7)-2;
        d.Store(other,jumps,step,i%3==1);
        d.Store(other,jumps,step,i%3!=1);
        d.Store(a,jumps,step,i%3==2);
        a.y=-0.f;
        d.Store(a,jumps,step,false);
        d.Index(jumps,step);
        d.Index(jumps,step);
        for (int k=1;k<7;++k) d.Index(k,k%3+1);
        d.Index(5,3);
        d.Show(i);
        for (U k=0;k<population;++k) d.Grant((k*7+i)%population,i%2);
        for (U k=0;k<population;++k) {
            d.Grant(population-1-k,k+2);
            d.Grant(k,k+2);
            d.Grant(k,k+2);
        }
        d.Close();
        std::puts("");
        d.Finish();
    }
    return 0;
}
} // namespace skirmgrid
