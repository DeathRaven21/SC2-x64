#include "weapon_script.h"
#include "unit_runtime.h"
#include "build_occupancy.h"
#include "../circle_fixture.h"

namespace circle {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Rules {
    U vt=P(f),f[51]{},category[8]{},empty[8]{},bits=0;
    static U __thiscall Lookup(Rules* self,const char* key) {
        if (!std::strcmp(key,"TARGETCHASER")) return P(self->empty);
        Check(!std::strcmp(key,"PARALLELBUILDER"));
        return P(self->category);
    }
    Rules() {
        f[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    occupancy::Spatial terrain;
    Rules rules;
    unit32::Unit unit,victim;
    U u=unit.Obj(),v=victim.Obj();
    U sim[0xb70/4]{},s=P(sim),bp[0x950/4]{0x135aef0},b=P(bp),rng[628]{};
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),slots[1]{w},spec[0x3c0/4]{},gun=P(spec);
    U attacker[0xb0/4]{0x1367f84},a=P(attacker),queue[11]{},army[3]{};
    U agent[0xf8/4]{},n=P(agent),stats[16]{};
    Original() {
        Call(0x107ab40);Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(terrain.map);Word(s+0x924)=P(rng);
        Word(u+0x1ac)=Word(v+0x1ac)=s;Word(u+0x19c)=Word(v+0x19c)=b;
        Word(u+0x75c)=P(queue);Word(u+0x1b0)=P(army);
        Word(a+0x40)=u;Word(a+0x90)=P(slots);Word(a+0x94)=P(slots+1);
        Call(0x5aa410,{0,0,0,0,gun+0x288});
        Word(gun+0x84)=6;Word(gun+0xc8)=Bits(180);
        Word(w+0x44)=s;Word(w+0x48)=gun;Word(w+0x50)=a;
        Word(w+0x54)=u;Word(w+0x98)=~0u;Word(w+0xd0)=Bits(1);
        Word(w+0x7c)=127;Byte(w+0x10f)=1;
        Word(v+0x154)=1;Word(n+8)=P(stats);
    }
    void Test(const Data& t) {
        terrain.Begin(t.terrain);
        Call(0x411580,{t.seed,0,P(rng)});Word(s+0x920)=t.tick;
        rules.bits=t.parallel;
        Word(s+0xab8)=P(&t.gravity);
        std::memcpy(&Word(u+0xb0),&t.position,12);
        Word(u+0x318)=(t.building?1u<<5:0)|(t.repair?1u<<16:0);
        Call(0x664000,{u+0x78c,t.hasBuilder?v+8:0});
        Word(u+0x848)=t.attacker?a:0;
        Byte(w+0x10c)=t.enabled;Word(w+0xc4)=Bits(t.reach);Word(w+0xcc)=Bits(t.reach*t.reach);
        std::memcpy(&Word(v+0xb0),&t.center,12);std::memcpy(&Word(v+0xcc),&t.center,12);
        Byte(v+0x9af)=t.airborne;
        Word(v+0x768)=t.agent?n:0;stats[0]=Bits(t.radius);Byte(n+0x18)=t.mobile;
        U air=b+0x2d4;
        Byte(air+3)=t.change;Byte(air+4)=t.orient;
        Byte(air)=t.forward;Word(air+12)=Bits(t.bank);Word(air+0x7c)=Bits(t.start);
        Word(air+0x20)=Bits(t.changeRatio);Word(air+0x24)=Bits(t.frequency);
        Word(air+0x2c)=Bits(t.low);Word(air+0x28)=Bits(t.high);
        Word(air+0x30)=Bits(t.cross);Word(air+0x1c)=Bits(t.pace);Word(air+0x60)=Bits(t.cruise);
        Word(b+0x724)=Bits(t.attackHeight);Word(b+0x738)=Bits(t.elevation);
        U target[8]{t.kind,0,0,0,0,0,~0u,0};
        Call(0x664000,{P(target)+4,t.kind==1?v+8:0});std::memcpy(target+3,&t.center,12);
        U motion[0x200/4]{u},m=P(motion);
        Word(m+0xa4)=t.expiry;std::memcpy(&Word(m+0x18),&t.goal,12);
        Byte(m+0x8f)=t.turnLeft;Word(m+0x94)=Bits(t.offset);Word(m+0x98)=Bits(t.initial);
        Word(m+0x48)=Bits(t.altitude);std::memcpy(&Word(m+0xb4),&t.prior,12);
        U body[24]{},out[12]{},velocity[3]{};
        std::memcpy(body+0x38/4,&t.rotation,16);std::memcpy(body+0x48/4,&t.velocity,12);
        Call(0x7b8060,{0,0,0,0,0,m},{P(body),P(out),P(velocity),P(target)});
        Show(Byte(m+0x8f));Show(Word(m+0x94));Show(Word(m+0x98));Show(Word(m+0xa4));Show(rng[624]);
        for (U q:velocity) Show(q);
        for (U i=3;i<9;++i) Show(out[i]);
        Dynamics f(t.i);
        Byte(air+7)=f.wing;Byte(air+6)=f.hoverAttack;
        Word(u+0x318)|=f.States();Word(u+0x31c)=f.attack?1024:0;
        std::memcpy(&Word(u+0xa0),&t.rotation,16);
        std::memcpy(&Word(u+0x6d0),f.attr,12);
        std::memcpy(&Word(air+0x40),f.gain,32);
        Word(air+0x68)=Bits(t.lift);Word(air+0x8c)=Bits(t.turn);Word(air+0x38)=Bits(t.combat);
        Word(air+0x84)=Bits(t.tight);Word(air+0x34)=Bits(3);
        Word(u+0x8a0)=Bits(t.top);Word(u+0x6c4)=Bits(t.height);
        Word(b+0x7a0)=Bits(f.wobble);Word(b+0x7a4)=Bits(f.rate);
        Word(m+0xa0)=t.mode;Word(m+0x88)=t.approach;Word(m+0x7c)=f.stopped;
        Word(m+0x5c)=Bits(t.landing);Word(m+0x4c)=Bits(t.surface);Word(m+0x9c)=Bits(t.offset);
        body[1]=Bits(f.mass);std::memcpy(body+0x14/4,&f.inertia,12);
        std::memcpy(body+0x54/4,&f.spin,12);
        std::memcpy(&Word(m+0xd8),&f.sway,12);std::memcpy(&Word(m+0xe4),&f.swayVelocity,12);
        std::memcpy(&Word(m+0xf0),&f.swayTarget,12);
        U force[6]{};
        Call(0x7b8900,{},{m,P(body),P(&t.difference),P(&t.direction),P(&t.facing),P(&t.arrival),
                            P(force),P(target)});
        Show(Word(m+0xa4));Show(rng[624]);
        for (U k:force) Show(k);
        for (U off=0xd8;off<0x120;off+=4) Show(Word(m+off));
        U angular[3]{};
        Call(0x7bbeb0,{0,0,0,0,P(body)+0x38},{P(angular)});
        for (U k:angular) Show(k);
        if (t.kind) {
            if (t.airborne) Word(v+0x154)=16;
            auto offset=t.goal-t.position;
            Show(CallSSE(0x7b6d70,{P(target),0,0,0,0,P(&offset)},{m}));
            Word(v+0x154)=1;
        }
        Call(0x664000,{P(target)+4,0});
    }
    ~Original() {
        Call(0x664000,{u+0x78c,0});
        Call(0x5a7c20,{gun+0x288});
        Word(0x18ca52c)=0;
    }
};
} // namespace circle
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x107a7d0,0x107a830,0x107a890,0x107a8f0}) Call(f);
    int result=circle::RunCases<circle::Original>(argc,argv);
    weaponvm::Finish();
    return result;
}
