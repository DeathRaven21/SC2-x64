#include "navigation_agent.h"
#include "../navtick_fixture.h"

namespace navtick {
using nav32::Byte;
using nav32::Read;
using nav32::Write;
struct Original : Board {
    U manager=0,agents[count]{};
    nav32::Grid grid{side,side,bytes};
    Original() { Call(0xb428a0,{0,0,0,0,P(&manager)}); }
    ~Original() {
        ClearBindings();
        Call(0xb42900,{0,0,0,0,0,P(&manager)});
    }
    void ClearBindings() {
        for (auto a:agents) if (a) Write(a+0xac,0);
    }
    void Clear(Frame& f) {
        ClearBindings();
        Call(0xb42940,{P(&manager)});
        Board::Clear(f);
    }
    void Add(U j,const Data& d) {
        auto a=agents[j]=Call(0xb42950,{P(&manager)},{Bits(d.x),Bits(d.z),P(d.dir)});
        U p=Read(a+8);
        Write(a+0xac,P(grid.owner));
        Byte(a+0xa0)=d.flags&6;Byte(a+0x54)=d.flags>>4&1;
        Byte(a+0x21)=(d.flags>>5)%7==0;
        Byte(p+0x28)=(d.flags>>7)&1;
        Write(p,Bits(d.radius));Write(p+0x30,Bits(d.padding));
        Write(a+0x84,d.mask);Byte(p+5)=d.mode;Byte(p+4)=d.priority;
        Write(a+0xa4,Bits(d.damping));
        Call(0xb429a0,{P(&manager),0,0,0,a},{d.plane});
        Call(0xb363d0,{P(d.goal),0,0,0,0,a});
    }
    void Group(bool active) {
        for (U i=0;i<2;++i) {
            U h=0;
            Call(0xb429d0,{P(&manager),0,0,0,P(&h)});
            for (U j=i;j<1+2*i;++j) Call(0xb37ac0,{0,0,0,0,agents[j]},{P(&h)});
            Write(h+8,Read(h+8)-1);
        }
        if (active) {
            U h=0;
            Call(0xb429d0,{P(&manager),0,0,0,P(&h)});
            for (U j=3;j<count;++j) Call(0xb37ac0,{0,0,0,0,agents[j]},{P(&h)});
            Call(0xb3ceb0,{Read(h)});
            Write(h+8,Read(h+8)-1);
        }
    }
    void Step(const Frame& f) {
        auto a=agents[f.subject];
        if (f.phase%7==2) Call(0xb363d0,{P(f.target),0,0,0,0,a});
        if (f.phase%13==3) Call(0xb429a0,{P(&manager),0,0,0,a},{f.plane});
        if (f.phase%11==5) Call(0xb429b0,{a});
        if (f.phase%9==7) {
            Write(a+0x98,Bits(f.amount[0]));Write(a+0x9c,Bits(f.amount[1]));
            if (!(Byte(a+0xa0)&2)) Write(a+0xa4,Bits(.875f));
        }
        Call(0xb42330,{manager},{Bits(f.dt)});
        if (U h=Read(agents[3]+0x44)) {
            U g=Read(h),slots=Read(g+0x84);
            Out(Read(g+4)?Read(Read(g+4)):0);Out(Byte(g+10)&31);Out(Byte(g+0x4c)&3);
            Out(Read(g+0x14));Out(Read(g+0x18));Out(Read(g+0x38));Out(Read(g+0x34));
            Out(Read(g+0x76)&65535);Out(Read(g+0x78)&65535);
            for (U j=Read(slots+0x38);j;j=Read(slots+64*j+0x38)) {
                U s=slots+64*j;
                Out(Read(Read(s)));Out(Read(Read(s)+0x48));
                Out(Read(s+4));Out(Byte(s+0x35)&7);Out(Read(s+0x24));Out(Read(s+0x28));
            }
        }
    }
    void Report(U j) {
        U a=agents[j];
        for (U off:{0xc,0x10,0x19,0x1d}) Out(Read(a+off));
        Out(Byte(a+0x18)&3);
        for (U off:{0x28,0x2c,0x30,0x34,0x38,0x3c,0x58,0x5c,0x88,0x8c,
                    0x98,0x9c,0xe0,0xe4,0xe8,0xec}) Out(Read(a+off));
        Out(Read(a+0xc0)>>16);Out(Read(a+0xf0)&65535);Out(Read(a+0xf0)>>16);
        Out(Byte(a+0xa9));Out(Read(a+0x44)!=0);
    }
};
} // namespace navtick
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navtick::Run<navtick::Original>(argc,argv);
}
