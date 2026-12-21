#pragma once
#include "unit_runtime.h"
#include "spatial_entities.h"
#include "build_occupancy.h"
#include "navigation_agent.h"
#include "../navcontrol_fixture.h"

namespace navcontrol {
using bvser32::Word;
using nav32::Byte;
struct OriginalEngine {
    occupancy::Spatial terrain;
    U sim[0xb70/4]{},s=P(sim),army[0x300/4]{0x137c9bc};
    U bpVT[6]{0,0,0,0,0x5a7620},bp[0x930/4]{P(bpVT)};
    OriginalEngine() {
        Word(0x18ca52c)=s;
        Word(s+0x8d0)=P(terrain.map);
        terrain.map[2]=2;terrain.map[3]=1;terrain.map[4]=13;terrain.map[5]=11;
    }
};
struct Observer {
    U* vt;
    U prev,next,nav;
    static void __thiscall Event(Observer* o,U event) {
        Log(0x100+event);Log(Word(o->nav+0x60));Log(Word(o->nav+0x64)!=0);
    }
    explicit Observer(U n) :prev(n+4),next(n+4),nav(n) {
        static U table[]{P(reinterpret_cast<void*>(Event))};
        vt=table;
        Word(n+4)=Word(n+8)=P(&prev);
    }
};
struct Original : nav32::Agent {
    unit32::Unit unit;
    unit32::Entity target;
    U u=unit.Obj(),tgt=target.Obj(),motion[0x140/4]{u},m=P(motion);
    U queue[12]{},command[0x160/4]{},entry[2]{P(command)+4,0};
    U nav[0x88/4]{},n=P(nav);
    Observer observer{n};
    U area[9]{};
    bool air;
    Original(OriginalEngine& e,const Frame& t):air(t.air) {
        e.terrain.Begin(t);
        Word(e.s+0x920)=t.tick;
        Byte(P(e.army)+0x194)=t.unrestricted;
        Byte(P(e.bp)+0x2d6)=t.flying;
        e.bp[0x350/4]=Bits(t.radius);e.bp[0x754/4]=Bits(t.acceleration);
        std::memcpy(e.bp+0xdc/4,&t.primary,16);std::memcpy(e.bp+0xec/4,&t.alternate,16);
        Word(u+0x75c)=P(queue);queue[4]=P(entry);queue[5]=P(entry)+(t.queued?8:0);
        Word(u+0x1ac)=e.s;Word(u+0x1b0)=P(e.army);Word(u+0x19c)=P(e.bp);
        std::memcpy(&Word(u+0xb0),&t.old,12);std::memcpy(&Word(tgt+0xa8),&t.old,12);
        Word(u+0x154)=t.layer;Byte(u+0x18f)=t.alt;Word(u+0x318)=t.tag;Byte(u+0x9af)=t.flying;
        Word(u+0x758)=m;Word(u+0x768)=a;
        Word(m+0x74)=8;Word(m+0x24)=Bits(1);Word(m+0x28)=Bits(-2);Word(m+0x2c)=Bits(3);
        Word(m+0x30)=Bits(.4f);Word(m+0x34)=Bits(.3f);Word(m+0x38)=Bits(.1f);
        Word(m+0xac)=U(-11);
        Set(0x28,t.state);Flag(0x54)=t.through;Set(0x6c,Bits(.5f));
        Set(0x68,0x70003);Set(12,Bits(t.old.x));Set(16,Bits(t.old.z));Set(20,Bits(t.old.y));
        Set(0x60,Bits(t.point.x));Set(0x64,Bits(t.point.z));
        params[4]=Bits(6);params[9]=Bits(2);
        if (t.group) Set(0x44,P(handle));
        Byte(g+0x4c)=t.placement;Byte(g+10)=t.groupFlags;
        nav[0]=air ? 0x13659d4:0x136593c;
        Word(n+0x58)=u;Word(n+0x60)=t.status;
        std::memcpy(&Word(n+(air?0x78:0x6c)),&t.point,12);
        Call(0x664000,{n+0x64,tgt});
        if (air) {
            std::memcpy(&Word(n+0x6c),t.mu ? &t.old:&t.point,12);
            Byte(n+0x84)=1;
        } else Word(n+0x78)=t.different?0x60003:0x70003;
        std::memcpy(area,&t.area,16);
    }
    U Invoke(U offset,std::initializer_list<U> args={}) {
        return Call(Word(nav[0]+offset),{0,n},args)&255;
    }
    void Snapshot() {
        U out[3]{};
        Invoke(0x30,{P(out)});
        Raw(out,3);Raw(&Word(n+(air?0x78:0x6c)),3);
        Log(Invoke(0x50));Log(Invoke(0x40));Log(Invoke(0x3c));
        Log(Word(n+0x64)==tgt+4);Log(Get(0x28));Log(Flag(0x54));
        Raw(agent+0x6c/4,1);Raw(agent+0x68/4,1);Raw(agent+0x60/4,2);
        Raw(motion+0x18/4,3);Raw(motion+0x24/4,3);
        Log(Word(m+0x74));Log(Byte(m+0x8c));Log(Word(m+0xac));
        Log(Word(u+0x318));Log(Byte(g+10));
        if (air) {Raw(&Word(n+0x6c),3);Log(Byte(n+0x84));}
    }
};
inline void Prepare() {
    bvser32::Redirect();spatial32::Prepare();nav32::Redirect();
    for (U init:{0x10671e0,0x106c0c0,0x106c0a0,0x106e430}) Call(init);
}
} // namespace navcontrol
