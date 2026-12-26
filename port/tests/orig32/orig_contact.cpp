#include <float.h>
#include "orig32.h"
#include "../contact_fixture.h"

namespace contact {
struct Original {
    U groups[2][0xb0/4]{},handles[2]{P(groups[0]),P(groups[1])};
    U slots[2][2][0x40/4]{},agents[2][0x100/4]{},params[2][0x40/4]{};
    void Init(U i,const Item& x) {
        auto* a=agents[i];
        auto* p=params[i];
        auto set=[&](U off,const auto& v){ std::memcpy(reinterpret_cast<B*>(a)+off,&v,sizeof(v)); };
        a[0]=x.id;a[2]=P(p);set(0xc,x.pos);
        set(0x84,x.mask);p[0]=Bits(x.radius);p[0x30/4]=Bits(x.padding);
        p[1]=x.priority|(x.mode<<8);p[6]=Bits(float(x.brake));
        set(0x54,B(x.flags&1));set(0xd8,B(x.forced));set(0x40,B((x.flags>>1)&1));
        set(0x28,x.state);set(0x19,x.current);set(0x1d,x.previous);
        set(0x2c,x.dir);set(0x58,x.facing);set(0x34,x.angle);
        set(0x68,x.goalCell);set(0xf0,3u|(2u<<16));
        set(0xe0,x.push);set(0x98,x.correction);set(0xe8,x.avoid);
        set(0x60,x.goal);set(0x70,x.dist);set(0x3c,2.f);set(0x90,Vec{3,4});
        set(0x21,B((x.flags>>2)&1));set(0x80,B((x.flags>>3)&1));
        if (x.group) {
            set(0x44,P(handles+x.group-1));set(0x48,i);
            auto* slot=reinterpret_cast<B*>(slots[x.group-1][i]);
            std::memcpy(slot+0x24,&x.slotPos,8);slot[0x35]=x.slot;
        }
    }
    void Test(const Trial& t) {
        for (U j=0;j<2;++j) {
            auto* g=groups[j];
            g[0x84/4]=P(slots[j]);g[0x34/4]=Bits(.25f*float(j+1));
            g[0x4c/4]=(t.formation>>j)&1;
        }
        Init(0,t.a);Init(1,t.b);
        Call(0xb45990,{0,P(agents[0])},{P(agents[1])});
        for (auto* a:agents) {
            for (U off:{0x28,0x38,0x2c,0x30,0x58,0x5c,0x3c,0x90,0x94,
                        0xe0,0xe4,0x98,0x9c,0xe8,0xec}) Out(a[off/4]);
            Out(a[0xf0/4]&65535);Out(a[0xf0/4]>>16);
        }
    }
};
} // namespace contact
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    if (contact::Run<contact::Original>(argc,argv)) return 1;
    _controlfp(_PC_24,_MCW_PC);
    return contact::Run<contact::Original>(argc,argv);
}
