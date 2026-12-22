#include "platoon_lua.h"
#include "unit_weapon.h"
#include "../platoontargetlua_fixture.h"

namespace platoontargetlua {
using bvser32::Word;
struct Original : platoonlua32::World<N+1> {
    U enemy[0x308/4]{0x137c9bc,0,5},enemies=1<<5;
    U bp[N+1][0x528/4]{},blips[N][0x2d8/4]{},ordered[N-1]{};
    U recon[8]{0x136722c,0,0,0,0,P(ordered),P(ordered+N-1),P(ordered+N-1)};
    U weapon[0x3c0/4]{},attacker[0xb0/4]{0x1367f84};
    weaponunit32::Weapon gun;
    U slot=gun.Obj();
    entityset32::Set structures;
    category32::Category mobile{},building{};
    inline static Original* current=nullptr;
    static U __thiscall At(void*,U n) {
        return n>=32 && n<=32+N ? P(current->bp[n-32]):0;
    }
    static U __thiscall Lookup(void*,const char* name) {
        if (!std::strcmp(name,"MOBILE")) return P(&current->mobile);
        aibrain32::Check(!std::strcmp(name,"STRUCTURE"));
        return P(&current->building);
    }
    Original() : World(init) {
        current=this;
        world.sim.rules.vt[7]=P(reinterpret_cast<void*>(At));
        world.sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        mobile.Init();building.Init();
        mobile.helper=building.helper=P(&world.sim.rules);
        building.Add(32+N);
        Word(side+0x270)=P(recon);
        Word(side+0x128)=P(&enemies);
        Word(side+0x12c)=P(&enemies)+4;
        Word(side+0x2f4)=P(&structures);
        Word(side+0x2f8)=Word(side+0x2fc)=P(&structures+1);
        Word(side+0x300)=Word(side+0x304)=32+N;
        structures.values[0]=units[N].Entity();
        structures.end+=4;
        for (U j=0;j<=N;++j) {
            bp[j][0x5c/4]=32+j;
            Word(units[j].Obj()+0x19c)=P(bp[j]);
            Word(units[j].Obj()+0x1b0)=side;
        }
        Call(0x5aa410,{0,0,0,0,P(weapon)+0x288});
        weapon[0x84/4]=6;
        attacker[0x40/4]=units[0].Obj();
        attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
        Word(slot+0x48)=P(weapon);Word(slot+0x54)=units[0].Obj();
        p[0].Add(1,"None");
        Call(0x8421d0,{0,0,0,0,0,1},{p[0].Obj(),units[0].Obj()});
        aibrain32::PutCategory(vm,world.sim.rules,"all",{33,34,35,36});
        aibrain32::PutCategory(vm,world.sim.rules,"odd",{33,35});
    }
    ~Original() {
        Call(0x5a7c20,{P(weapon)+0x288});
        mobile.Reset();building.Reset();
        current=nullptr;
    }
    void Set(Scene s) {
        auto position=[&](U j,Point v) {
            std::memcpy(reinterpret_cast<void*>(units[j].Obj()+0xb0),&v,12);
        };
        position(0,Actor(s));position(N,Base(s));
        Word(units[0].Obj()+0x848)=s.Vehicle()?P(attacker):0;
        Word(slot+0x7c)=s.FireMask();
        for (U j=1;j<N;++j) {
            auto u=units[j].Obj();
            Word(u+0x1b0)=s.Own(j)?side:P(enemy);
            Word(u+0x18c)=U(s.Dead(j))<<8;
            Word(u+0x318)=U(s.Attached(j))<<14;
            Word(u+8+0x14c)=s.Layer(j);
            bp[j][0x524/4]=Bits(s.Mass(j));bp[j][0x520/4]=Bits(s.Energy(j));
            blips[j][0x2cc/4]=s.Remember(j)?u+4:0;
            ordered[j-1]=P(blips[s.First(j-1)]);
            position(j,s.Position(j));
        }
    }
};
} // namespace platoontargetlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonlua32::Prepare({0x107ef30,0x107ef40,0x107ef50,0x107ef60,0x107ef70});
    Call(0x1067a50);
    Call(0xb661b0);
    return platoontargetlua::Cases<platoontargetlua::Original>(argc,argv);
}
