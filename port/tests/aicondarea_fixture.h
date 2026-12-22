#pragma once
#include <cstdio>
#include <cstdlib>
#include "float_fixture.h"
namespace aicondarea {
using U=unsigned;
constexpr U N=12;
struct Point { float x,y,z; };
struct Box { Point lo,hi; };
inline Box Bounds(Point p) { return {{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}}; }
struct Trial {
    U n;
    using F=float;
    Point Position(U j) const { return {24+F((3*n+5*j)%17)-8,j%3 ? 0.f:4.f,22+F((n+2*j)%15)-7}; }
    Point Center() const { return {24,0,22}; }
    F Radius() const { return F(3+n%9); }
    F Threshold() const {
        constexpr F x[]{0,1,2,.5f,4,6,8,10,-1,.75f,12};
        return x[n%11];
    }
    int First() const { return int(n/3%6)-1; }
    int Second() const { return int(n%5)-1; }
    bool Complete() const { return n&1; }
    bool Dead(U i) const { return (i+n)%9==0; }
    bool Building(U i) const { return (4*i+n)%7<3; }
    bool Excluded(U i) const { return (i+2*n)%5==0; }
    bool Destroyed(U i) const { return (i*3+n)%11==0; }
    bool Enemy(U i) const { return i%4==2; }
    bool Visible(U i) const { return (i+2*n)%3!=1; }
    U Id(U i) const { return i+1; }
    F Mass(U i) const { return F(i+1)*.75f; }
};
template<class Driver>
int Cases(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):192;
    Driver d;
    for (U n=0;n<count;++n) {
        Trial t{n};
        d.Prepare(t);
        const char* plan[]={"","AIR","AI\\Experimental\\LongPlanName","Mixed/Case","Plan\\x"};
        d.Select(plan[n%5],n%3!=1);
        for (U army:{0u,1u,2u,~0u}) std::printf(" %08x",d.Structures(t,army));
        std::putchar(' ');
        for (int k:{13,21,22,31,32,33,34,35}) std::putchar(d.Evaluate(k,t) ? '1':'0');
        std::putchar('\n');
    }
    return 0;
}
} // namespace aicondarea
