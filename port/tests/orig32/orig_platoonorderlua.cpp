#include "platoon_lua.h"
#include "../platoonorderlua_fixture.h"

namespace platoonorders {
struct Original : platoonlua32::World<> {
    U bp[8][0x420/4]{};
    U command[0x180/4]{};
    Original() : World(init) {
        aibrain32::PutCategory(vm,world.sim.rules,"all",{1,33,65,97,129,161,193,225});
        aibrain32::PutCategory(vm,world.sim.rules,"odd",{33,97,161,225});
        aibrain32::PutCategory(vm,world.sim.rules,"unused",{0,96});
        for (U j=0;j<8;++j) {
            U kind=j%3;
            if (j<3) p[0].Add(kind,"None");
            bvser32::Word(units[j].Obj()+0x19c)=P(bp[j]);
            Call(0x8421d0,{0,0,0,0,0,kind},{p[0].Obj(),units[j].Obj()});
        }
        Call(0x4fb060,{},{P(command)});
        command[0]=0x137b770;
        scripttask32::Attach(vm,P(command),"cmd");
    }
    ~Original() { Call(0x4fb400,{},{P(command)}); }
    void Trial(U i) {
        for (U j=0;j<8;++j) {
            Member m(i,j);
            U obj=units[j].Obj();
            bp[j][0x5c/4]=m.ordinal;
            bp[j][0x3fc/4]=U(m.air);
            bp[j][0x418/4]=U(m.surface);
            bp[j][0x404/4]=U(m.economy);
            bvser32::Word(obj+0xb0)=Bits(m.x);
            bvser32::Word(obj+0xb4)=Bits(m.y);
            bvser32::Word(obj+0xb8)=Bits(m.z);
            bvser32::Word(obj+0x18c)=U(m.flag==1)+(U(m.flag==2)<<8);
            bvser32::Word(obj+0x1a8)=U(m.flag==3)<<8;
        }
        Values v(i);
        auto& g=p[0];
        g.At(0x104)=U(v.a);g.At(0x108)=U(v.b);g.At(0x10c)=Bits(v.c);g.At(0x110)=Bits(v.d);
        *reinterpret_cast<unsigned char*>(g.Obj()+0x12d)=0;
        Run("sample("+std::to_string(i)+")");
        Show(g.At(0x104),g.At(0x108),g.At(0x10c),g.At(0x110),
             (g.At(0x12c)>>8)&255,platoon32::Text(g.Obj()+0xbc),Result());
    }
};
} // namespace platoonorders

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonlua32::Prepare({0x107f040,0x107f050,0x107f060,0x107f070,0x107f080,0x107f090,
                            0x107f0a0,0x107f0b0,0x107f0c0,0x107f0d0,0x107f0e0,0x107f0f0,
                            0x107f100,0x107f110,0x107f120,0x107f130});
    for (unsigned f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0xb661b0}) Call(f);
    return platoonorders::Cases<platoonorders::Original>(argc,argv);
}
