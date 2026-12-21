#pragma once
#include "float_fixture.h"
#include "../include/gpg/Geometry.h"
#include <string>

namespace debugcmdqueue {
using U=std::uint32_t;
using Vec=gpg::Vector3;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    int move,status;
    const char* name;
    bool agent,ground;
    Vec normal,position;
    float sizeX,sizeZ,rotation[4];
    U count,type[7];
    Vec targets[7];
    explicit Case(U n) {
        floats::Random r{0x7a06c0+n};
        move=int(n%11)-1;
        status=int((n/3)%5)-1;
        name=n%3==0 ? "short":"some-extremely-long-blueprint-id";
        agent=n%5!=0;
        ground=n%4!=0;
        normal=n%3==0 ? Vec{.25f,.9998f,-.1f}:Vec{0,1,0};
        position={r.Value(),r.Value(),r.Value()};
        sizeX=r.Value()*.01f;
        sizeZ=r.Value()*.01f;
        rotation[0]=n%2==0 ? 1.f:.70710677f;
        rotation[1]=rotation[3]=0;
        rotation[2]=n%2==0 ? 0.f:.70710677f;
        count=n%8;
        for (U j=0;j<count;++j) {
            type[j]=(7*n+j)%46;
            targets[j]={r.Value(),r.Value(),r.Value()};
        }
        if (count && n%11==0) targets[0].x=floats::FromBits(0x7fc00000);
    }
};
template<class Point>
void Screen(Point p,const char* text,int height,U color) {
    floats::Print(p);
    std::printf("%d %08x %s\n",height,color,text);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):128;
    for (U i=0;i<count;++i) {
        Case c(i);
        Driver test(c);
        test.Draw();
    }
    return 0;
}
} // namespace debugcmdqueue
