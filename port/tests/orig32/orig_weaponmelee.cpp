#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../weaponmelee_fixture.h"

namespace weaponmelee {
using bvser32::Word;
using floats::Bits;
struct Original {
    unit32::Unit shooter,victim;
    unit32::Entity plain;
    weaponunit32::Weapon weapon;
    U a[0x300/4]{},b[0x300/4]{},bp[0x3c0/4]{};
    U attacker[0xb0/4]{0x1367f84};
    U act=shooter.Obj(),w=weapon.Obj();
    U sphere[8]{},box[19]{};
    Vector3 point{};
    Original() {
        Word(act+0x19c)=P(a);
        Word(w+0x48)=P(bp);Word(w+0x50)=P(attacker);Word(w+0x54)=act;
        Word(P(bp)+0xc8)=Bits(180);
        Word(w+0xc8)=Bits(1);Word(w+0xcc)=Bits(16);Word(w+0xd0)=Bits(4);
        Word(plain.Obj()+0x194)=P(b);
        Word(victim.Entity()+0x194)=P(b);
    }
    void Prepare(const Sample& d) {
        auto fill=[&](U p,int i) {
            std::memcpy(reinterpret_cast<void*>(p+0xdc),d.main+i,2);
            std::memcpy(reinterpret_cast<void*>(p+0xec),d.alt+i,2);
        };
        fill(P(a),0);fill(P(b),1);
        std::memcpy(reinterpret_cast<void*>(act+0xb0),&d.from,12);
        *reinterpret_cast<B*>(act+0x18f)=d.useAlt[0];
        Word(victim.Obj()+0x758)=d.motion ? P(this):0;
        point=d.to;
        struct Box { Vector3 center,axis[3],extent; };
        Box value{d.to,{{1,0,0},{0,1,0},{0,0,1}},{d.sphere.radius,1,d.sphere.radius+.25f}};
        Vector3 zero{};
        Call(0x531110,{0,P(&d.sphere),P(&zero)},{P(sphere)});
        Call(0x531320,{P(&value),0,0,0,P(box),P(&zero)});
        for (U e:{plain.Obj(),victim.Entity()}) {
            Word(e+0x1d4)=d.shape==1 ? P(sphere):d.shape==2 ? P(box):0;
            std::memcpy(reinterpret_cast<void*>(e+0xa8),&d.to,12);
            *reinterpret_cast<B*>(e+0x187)=d.useAlt[1];
        }
    }
    U Pick(bool unit) { return unit ? victim.Entity():plain.Obj(); }
    void Melee(bool unit,float d) {
        U e=Pick(unit);
        Print(Call(0x7debc0,{0,0,0,0,0,e},{w,P(&d)}));Print(d);
        Print(Call(0x7df130,{0,w}));
    }
    void Test(bool unit,bool mode,float d) {
        *reinterpret_cast<B*>(P(attacker)+0xad)=mode;
        U e=Pick(unit);
        Print(Call(0x7df130,{e,w}));
        U t[8]{unit?1u:2u,0,0,0,0,0,~0u,0};
        if (unit) Call(0x664000,{P(t+1),e});
        std::memcpy(t+3,&point,12);
        Print(Call(0x7df170,{0,P(t)},{w}));
        Print(Call(0x7df170,{P(&d),P(t)},{w}));Print(d);
        Call(0x664000,{P(t+1),0});
    }
};
} // namespace weaponmelee
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return weaponmelee::Cases<weaponmelee::Original>(argc,argv);
}
