#include "spatial_entities.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../weaponintercept_fixture.h"

namespace intercept {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Silo {
    U methods[6]{0,0,0,0,0,P(reinterpret_cast<void*>(Ammo))},vt=P(methods);
    static U __thiscall Ammo(void*,U index) { if (index) std::abort();return 0; }
};
struct Original {
    spatial32::Space space{64,64};
    U map[0x1578/4]{},sim[0xb70/4]{},bp[0x3c0/4]{},body[0x300/4]{};
    U army[0x150/4]{},foes[3][3]{{},{0,0,1},{0,0,2}};
    U attacker[0xb0/4]{0x1367f84},a=P(attacker),b=P(bp);
    unit32::Unit owner;
    weaponunit32::Weapon weapon;
    Silo silo;
    U u=owner.Obj(),w=weapon.Obj(),items[count][0x3d8/4]{};
    Original() {
        Call(0x106fdf0);
        Word(P(sim)+0x8d0)=P(map);Word(P(sim)+0x928)=P(&space);
        Word(u+0x1ac)=P(sim);Word(u+0x1b0)=P(army);Word(u+0x860)=P(&silo.vt);
        Word(u+0xb0)=Word(u+0xb8)=Bits(32);Word(a+0x40)=u;
        Word(P(army)+0x128)=P(army)+0x138;Word(P(army)+0x12c)=P(army)+0x13c;Word(P(army)+0x138)=2;
        Word(w+0x44)=P(sim);Word(w+0x48)=b;Word(w+0x50)=a;Word(w+0x54)=u;
        Word(w+0x98)=~0u;Word(w+0xd0)=Bits(50);
        Call(0x5aa410,{0,0,0,0,b+0x288});Word(b+0x84)=6;Word(b+0xc8)=Bits(180);
        for (U i=0;i<count;++i) {
            auto e=P(items[i]);Word(e)=i?0x13747f4:0x1371a24;
            Word(e+0x194)=P(body);
            if (Call(0x67a450,{0,e}) || (i && Call(0x7895f0,{0,e})!=e)) std::abort();
            space.Add(e,i==count-1?0x100:0x400);
        }
    }
    void Prepare(const Sample& s) {
        Word(P(map)+0x1534)=s.water;
        Word(u+0x848)=s.stop==1 ? 0:a;Byte(b+0x139)=s.stop==2;Word(u+0x304)=s.stop==3;
        Word(u+0x318)=s.stop==4?1u<<13:0;
        Word(u+0x31c)=s.stop==5?1u<<15:s.stop==6?1u<<16:0;
        Byte(b+0x131)=s.mark;Word(b+0x11c)=Bits(s.tracking);
        Word(w+0x7c)=s.flags;Word(w+0xb0)=Bits(s.damage);
        Word(w+0xc4)=Bits(s.max);Word(w+0xc8)=Bits(s.min*s.min);Word(w+0xcc)=Bits(s.max*s.max);
        for (U i=0;i<count;++i) {
            auto e=P(items[i]);const auto& t=s.t[i];
            Word(e+0x1a8)=P(foes[t.army]);Word(e+0x14c)=t.layer;Byte(e+0x185)=t.dead;
            Word(e+0x344)=Bits(t.damage);Word(e+0x90)=Bits(t.max);
            Vec box[2]{{t.p.x-.25f,t.p.y-.25f,t.p.z-.25f},{t.p.x+.25f,t.p.y+.25f,t.p.z+.25f}};
            space.Update(e,&t.p,box);
        }
    }
    void Choose() {
        auto p=Call(0x6956b0,{0,a},{w});
        U i=0;
        while (i<count && P(items[i])!=p) ++i;
        if (p && i==count) std::abort();
        Print(i);if (p) Print(Word(p+0x344));
    }
    ~Original() {
        for (auto& item:items) space.Remove(P(item));
        Call(0x5a7c20,{b+0x288});
    }
};
} // namespace intercept
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();spatial32::Prepare();
    return intercept::Cases<intercept::Original>(argc,argv);
}