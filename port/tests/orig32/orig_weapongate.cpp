#include "unit_types.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../weapongate_fixture.h"

namespace weapongate {
using bvser32::Word;
using floats::Bits;
inline B& Byte(U p) { return *reinterpret_cast<B*>(p); }

static void VerifyFields() {
    unit32::Register();
    Call(0x1069950);Call(0x1069ef0);
    auto* type=reinterpret_cast<reftest::Type*>(bvser32::Lookup(0x1539c60));
    int found=0;
    for (auto* s=type->first;s!=type->end;++s) {
        for (auto* f=s->type->first;f!=s->type->end;++f) {
            auto check=[&](const char* name,int offset) {
                if (s->offset+f->offset==offset && !std::strcmp(f->name,name)) ++found;
            };
            check("CanFly",0x2d6);
            check("Winged",0x2db);
            check("MaxAirspeed",0x334);
            check("AttackElevation",0x724);
            if (!std::strcmp(s->name,"AI") && !std::strcmp(f->name,"Attacker"))
                for (auto* g=f->type->first;g!=f->type->end;++g)
                    if (!std::strcmp(g->name,"NeedUnpack") && s->offset+f->offset+g->offset==0x229) ++found;
        }
    }
    if (found!=5) { std::fprintf(stderr,"Expected 5 unit fields, found %d\n",found);std::abort(); }
    Call(0xb661b0);
    Call(0x1098220);
}
struct Original {
    U map[0x1540/4]{},sim[0x940/4]{},bp[0x3c0/4]{},body[0x900/4]{},motion[0x130/4]{};
    U emptyPose[0x84/4]{},pose=P(emptyPose);
    unit32::Unit unit;
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),u=unit.Obj();
    Original() {
        Word(P(sim)+0x8d0)=P(map);
        Word(u+0x1ac)=P(sim);Word(u+0x758)=P(motion);
        Word(u+0x19c)=P(body);Word(u+0x82c)=P(&pose);
        Word(w+0x54)=u;Word(w+0x48)=P(bp);
    }
    void Test(const Sample& d) {
        Word(P(map)+0x1534)=d.wet;Word(P(map)+0x1538)=Bits(d.water);
        Byte(P(body)+0x229)=d.unpack;Byte(P(body)+0x2d6)=d.fly;Byte(P(body)+0x2db)=d.winged;
        Word(P(body)+0x334)=Bits(d.speedLimit);Word(P(body)+0x724)=Bits(d.elevation);
        Byte(P(bp)+0x141)=d.animation;Byte(P(bp)+0x142)=d.locks;
        Byte(P(bp)+0x120)=d.above;Byte(P(bp)+0x126)=d.below;
        Byte(P(bp)+0x123)=d.automatic;Byte(P(bp)+0x132)=d.bomb;
        Word(P(bp)+0xdc)=Bits(d.maxRange);Word(P(bp)+0xe4)=Bits(d.minRange);
        Byte(w+0x10d)=d.ready;Word(w+0x98)=U(d.bone);
        Word(u+0x154)=d.layer;Word(u+0x304)=d.blocked;
        std::memcpy(reinterpret_cast<void*>(u+0x318),&d.flags,8);
        Word(u+0x6c8)=Bits(d.multiplier);
        std::memcpy(reinterpret_cast<void*>(u+0xa0),d.q,16);
        std::memcpy(reinterpret_cast<void*>(u+0xb0),&d.location,12);
        std::memcpy(reinterpret_cast<void*>(u+0xcc),&d.previous,12);
        Word(u+0xd8)=Bits(1);
        std::memcpy(reinterpret_cast<void*>(u+0x1b4),d.pending,16);
        std::memcpy(reinterpret_cast<void*>(u+0x1c4),&d.location,12);
        std::memcpy(motion+12,&d.velocity,12);Word(P(motion)+0x48)=Bits(d.offset);
        Vector3 forward{};
        Call(0x7de390,{w,0,0,0,P(&forward)});
        Print(forward);
        U t[8]{};
        Print(Call(0x7de040,{0,0,0,0,0,w},{P(t)})&255);
        t[0]=2;std::memcpy(t+3,&d.target,12);
        Print(Call(0x7de040,{0,0,0,0,0,w},{P(t)})&255);
    }
};
} // namespace weapongate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    weapongate::VerifyFields();
    return weapongate::Cases<weapongate::Original>(argc,argv);
}
