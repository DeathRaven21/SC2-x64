#pragma once
#include "skirmgrid_fixture.h"

namespace aicondposition {
using namespace aiplacement;
constexpr U maxPoints=66;
struct Trial {
    U i;
    U location() const { return i%11<6 ? 1:i%11<8 ? 3:i%11==8 ? 0:i%11==9 ? 2:4; }
    U relative() const { return i%23==10 ? 2:i/3%2; }
    U tick() const { return (i%5==1 ? ~0u:298+i%4); }
    bool rush() const { return i%4==1; }
    float radius() const { return float(i%7); }
    float category() const { return i%6>1 ? float(i%5+1):-1.f; }
    int minCount() const { return int(i/5%3)-1; }
    int maxCount() const { return i%4==3 ? -1:1+int(i%6); }
    U rings() const { return i%3; }
    int threat() const { return int(i*7%28); }
    int maxThreat() const { return i%9 ? 20:-1; }
    int minThreat() const { return i%17 ? -1:18; }
    bool allowItem() const { return i%19!=0; }
    bool live() const { return i%13!=5; }
    bool builder() const { return i%17!=5; }
    bool pool() const { return i%3!=0; }
    bool transport() const { return i%4==0; }
    U moveType() const { return i%3==1 ? 5:7; }
    U count() const { return i%31==0 ? maxPoints:i%8; }
    V point(U j) const {
        return {float(2+(j*7+2*i)%11),float(j%5),float(2+(j*5+3*i)%11)};
    }
    bool occupied(U j) const { return (j+i)%4!=2; }
    U walls(U j) const { return (j+i)%3; }
    bool checkWalls() const { return i%3!=1; }
    U jump() const { return 1+i%5; }
    U step() const { return 1+i%3; }
    V origin() const { return {float(i%10+2)+.5f,3.f,float((i+5)%10+2)}; }
};

inline void Position(V p) {
    std::printf(" %x.%x.%x",placement::Bits(p.x),placement::Bits(p.y),placement::Bits(p.z));
}
template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Board b(i);
        Configure(b,i);
        b.noMass=false;
        d.Start(i,b);
        V center=i%23==0 ? V{}:V{b.center.x,0,b.center.z};
        d.Open(center,i%2);
        d.Prepare(t);
        std::printf("%u",i);
        Position(d.Build(t));
        std::printf(" %d",d.Evaluate(t,48));
        d.Trace();
        Position(d.Defense(t));
        std::printf(" %d",d.Evaluate(t,49));
        d.Trace();
        d.End(t);
        d.Close();
        std::puts("");
        d.Finish();
    }
    return 0;
}
} // namespace aicondposition
