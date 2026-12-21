#pragma once
#include "float_fixture.h"

namespace pulse {
using U=std::uint32_t;
using floats::Bits;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Event(char kind,U id) { std::printf("%c%u ",kind,id); }
struct Pose { float v[7]; };
struct Lamp { U words[15]; };
struct Case {
    U id;
    bool thread;
    Pose parent,offset,local;
    Lamp lights[10];
    static Pose Make(floats::Random& r) {
        auto q=[&] { return float(int(r.Next()%127)-63)/97.f; };
        return {{q(),q(),q(),q(),r.Value(),r.Value(),r.Value()}};
    }
    explicit Case(U i,floats::Random& r)
        : id(i),thread(i%3!=0),parent(Make(r)),offset(Make(r)),local(Make(r)) {
        for (auto& l:lights) for (auto& x:l.words) x=r.Next();
    }
};
struct Step {
    U tick;
    bool parent,sameTick,waiting,scroller,install;
    int first,second;
    Step(U i,U j) : tick(i*13+j),parent((i+j)%4<2),sameTick((i+j)%3==0),
        waiting((i+j)%5!=0),scroller((i+j)%3!=1),install(j==2 || j==5 || j==6),
        first(int((i+j)%7)-2),second(int((i*3+j)%8)-2) {}
};
inline void State(int result,U lastTick,U ticks,U pending,bool waiting,bool dirty,const Pose& p,float rate) {
    std::printf("%d,%u,%u,%u,%d,%d ",result,lastTick,ticks,pending,waiting,dirty);
    Print(p);
    Print(rate);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1 ? U(std::atoi(argv[1])):512;
    floats::Random r{0x760020};
    for (U i=0;i<count;++i) {
        Case c(i,r);
        std::printf("%u ",i);
        {
            T driver(c);
            for (U j=0;j<9;++j) driver.Execute(Step(i,j));
            driver.Lights(c);
        }
        std::puts("");
    }
    return 0;
}
} // namespace pulse
