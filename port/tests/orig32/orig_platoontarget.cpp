#include "platoon_order_host.h"
#include "spatial_entities.h"
#include "unit_weapon.h"
#include "../platoon_target_fixture.h"

namespace ptarget {
struct Driver : Original {
    spatial32::Space space{16,16};
    struct Recon {
        U* vt=table;
        U table[21]{};
        bool visible[N]{};
        static U __thiscall Blip(Recon* self,U unit) {
            U id=Word(unit+0x198);
            Check(id && id<=N);
            return self->visible[id-1]?P(self):0;
        }
        Recon() { table[19]=P(reinterpret_cast<void*>(Blip)); }
    } recon;
    U enemy[0x308/4]{0x137c9bc,0,35},bits=8;
    U bp[0x3c0/4]{},attackers[2][0xb0/4]{},slots[2]{};
    weaponunit32::Weapon guns[2];
    explicit Driver(Scenario s) : Original(Trial{0}) {
        Word(sim+0x928)=P(&space);
        Word(army+0x270)=P(&recon);
        U set=army+0x120;
        Word(set)=1;Word(set+8)=P(&bits);Word(set+12)=P(&bits)+4;
        Call(0x5aa410,{0,0,0,0,P(bp)+0x288});
        Word(P(bp)+0x84)=6;
        for (int i=0;i<2;++i) {
            auto u=units[i].Obj(),a=P(attackers[i]),w=guns[i].Obj();
            slots[i]=w;
            Word(a)=0x1367f84;Word(a+0x40)=u;
            Word(a+0x90)=P(slots+i);Word(a+0x94)=P(slots+i+1);
            Word(w+0x48)=P(bp);Word(w+0x54)=u;Word(w+0x7c)=s.Mask(i);
            if (s.Attacker(i)) Word(u+0x848)=a;
            Word(u+0x18c)=s.Building(i)|(s.Dead(i)<<8);
            Call(0x8421d0,{0,0,0,0,0,1},{platoon.Obj(),u});
        }
        for (int i=2;i<N;++i) {
            auto u=units[i].Obj(),e=u+8;
            if (!s.Own(i)) Word(u+0x1b0)=P(enemy);
            if (s.All(i)) empty.Add(32+i);
            recon.visible[i]=s.Visible(i);
            Word(e+0x14c)=s.Layer(i);
            Word(u+0x18c)=s.Dead(i)<<8;
            Word(e+0x88)=s.Flag(i)?2:0;
            Word(u+0x318)=s.Attached(i)?1<<14:0;
            auto v=s.Position(i);
            Point box[]={{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}};
            space.Add(e,0x100);
            space.Update(e,&v,box);
        }
        Category categories[3]{};
        for (int k=0;k<s.Priorities();++k) {
            categories[k].Init();
            for (int i=2;i<N;++i) if (s.InTier(k,i)) categories[k].Add(32+i);
        }
        U priorities[]{0,P(categories),P(categories+s.Priorities()),P(categories+3)};
        Call(0x7e9140,{platoon.Get(1)+0x48},{P(priorities)});
        for (int k=0;k<s.Priorities();++k) categories[k].Reset();
    }
    ~Driver() {
        for (int i=2;i<N;++i) space.Remove(units[i].Entity());
        Call(0x5a7c20,{P(bp)+0x288});
    }
    void CanAttack(int i) {
        Value(Call(0x840720,{units[i].Obj()},{platoon.Get(1)})&255);
    }
    void Find(U kind,U side,bool gate,Point p,float radius) {
        auto u=Call(0x8432b0,{0,kind,platoon.Obj()},{side,gate,P(&p),Bits(radius)});
        Value(u?Word(u+0x198):0);
    }
};
} // namespace ptarget
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=ptarget::Cases<ptarget::Driver>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    return result;
}
