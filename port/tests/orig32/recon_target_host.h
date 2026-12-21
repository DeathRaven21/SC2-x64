#pragma once
#include "cmdr_host.h"
#include "spatial_entities.h"
#include "unit_weapon.h"
#include "../recon_target_fixture.h"

namespace reconTarget {
using namespace platoon32;
struct Original : cmdr::Original {
    spatial32::Space space{16,16};
    struct Recon {
        U* vt=table;
        U pad[3]{},list[4]{},table[21]{};
        bool visible[N]{};
        static U __thiscall Blip(Recon* self,U unit) {
            U id=Word(unit+0x198);
            Check(id && id<=N);
            return self->visible[id-1]?P(self):0;
        }
        Recon() { table[7]=0x67e500;table[19]=P(reinterpret_cast<void*>(Blip)); }
    } recon;
    U enemy[0x308/4]{0x137c9bc,0,35},enemyBrain[0xf8/4]{0x1362c30},bits=8;
    U bp[0x3c0/4]{},attacker[0xb0/4]{0x1367f84};
    U blips[N][0x2d8/4]{},ordered[N-1]{};
    weaponunit32::Weapon gun;
    U slot=gun.Obj();
    Category category{};
    explicit Original(Scene s) : cmdr::Original(cmdr::Scenario{4}) {
        Word(sim+0x928)=P(&space);
        Word(army+0x270)=P(&recon);
        enemy[0x268/4]=sim;enemy[0x26c/4]=P(enemyBrain);
        enemyBrain[0x34/4]=P(enemy);enemyBrain[0xcc/4]=sim;
        U set=army+0x120;
        Word(set)=1;Word(set+8)=P(&bits);Word(set+12)=P(&bits)+4;
        Call(0x5aa410,{0,0,0,0,P(bp)+0x288});
        Word(P(bp)+0x84)=6;
        attacker[0x40/4]=actor;
        attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
        Word(slot+0x48)=P(bp);Word(slot+0x54)=actor;Word(slot+0x7c)=s.FireMask();
        if (s.Vehicle()) Word(actor+0x848)=P(attacker);
        Word(Word(platoon.At(0x38))+0x28)=1;
        category.Init();
        for (int i=1;i<N;++i) {
            auto u=units[i].Obj(),e=u+8;
            if (!s.Own(i)) Word(u+0x1b0)=P(enemy);
            if (s.Included(i)) category.Add(32+i);
            recon.visible[i]=s.Visible(i);
            if (s.Remember(i)) blips[i][0x2cc/4]=u+4;
            Word(e+0x14c)=s.Layer(i);
            Word(u+0x18c)=(U(s.Dead(i))<<8)|(U(s.Alternate(i))<<24);
            Word(u+0x94)=Bits(s.Health(i));
            Word(u+0x318)=s.Attached(i)?1<<14:0;
            auto b=types[i].Obj();
            Word(b+0x524)=Bits(s.Mass(i));Word(b+0x520)=Bits(s.Energy(i));
            Word(b+(s.Alternate(i)?0xec:0xdc))=s.Footprint(i);
            Word(b+0x8e4)=P(&slot);Word(b+0x8e8)=P(&slot)+4*s.Armed(i);
            auto v=s.Position(i);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&v,12);
            Point box[]={{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}};
            space.Add(e,0x100);space.Update(e,&v,box);
        }
        for (int i=0;i<N-1;++i) ordered[i]=P(blips[s.First(i)]);
        recon.list[1]=P(ordered);recon.list[2]=recon.list[3]=P(ordered+N-1);
    }
    ~Original() {
        for (int i=1;i<N;++i) space.Remove(units[i].Entity());
        Call(0x5a7c20,{P(bp)+0x288});
        category.Reset();
    }
};
} // namespace reconTarget
