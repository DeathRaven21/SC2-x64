#pragma once
#include "attack_order.h"
#include "spatial_entities.h"
#include "../guardcombat_fixture.h"

namespace orders {
template<bool escort> struct Guard : Live {
    spatial32::Space space{16,16};
    U team[0x278/4]{},methods[48]{},foe[3]{0,0,1},contact[3]{P(army.reconMethods),0,v};
    U priority[10]{},empty[10]{},desc[14]{},db[8]{},intel[12]{};
    U guard=0,scan=0;
    static U __thiscall Lookup(U* self,const char* name) {
        if (!std::strcmp(name,"DIRECTFIRE")) return self[1];
        return self[2];
    }
    static U __thiscall Recon(U* self) { return self[1]; }
    static U __thiscall Find(U* self,U unit) { Check(unit==self[2]);return self[1]; }
    U rule[3]{P(rules.methods),P(&rules.direct),P(empty)};
    Guard() {
        for (U f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220,0x106fdf0}) Call(f);
        Word(0x18cebbc)=0x7fc00000;
        rules.methods[50]=P(reinterpret_cast<void*>(Lookup));Word(P(sim)+0x8cc)=P(rule);
        Word(P(sim)+0x928)=P(&space);
        Word(P(sim)+0x9cc)=P(db);db[6]=db[7]=P(db+6);
        map[4]=map[5]=16;
        std::memcpy(methods,reinterpret_cast<void*>(0x137c9bc),sizeof(methods));
        methods[7]=army.methods[7];methods[8]=P(reinterpret_cast<void*>(Recon));methods[40]=army.methods[40];
        army.reconMethods[19]=P(reinterpret_cast<void*>(Find));
        team[0]=P(methods);team[1]=P(contact);team[0x100/4]=e+8;
        Word(P(team)+12+0xe4)=P(army.stage.data);
        Word(P(team)+0x128)=P(team)+0x138;Word(P(team)+0x12c)=P(team)+0x13c;
        Word(P(team)+0x138)=2;
        Word(u+0x1b0)=Word(e+0x1b0)=P(team);
        Word(v+0x1b0)=P(foe);
        Call(0x630860,{b+0x2cc,0,0,0,v});records[1]=4;
        Check(Call(0x7a29d0,{},{u+0x8c8})==u+0x8c8);
        Word(v+8+0x234)=P(intel);
        space.Add(v+8,0x100);
        Word(e+0x1ac)=P(sim);Word(e+0x19c)=P(body);Word(e+0x198)=0x81000005;
        Word(e+0xa0)=Word(e+0xbc)=Bits(1);
        Word(e+0xb0)=Word(e+0xb8)=Word(e+0xcc)=Word(e+0xd4)=Bits(2);
        Word(u+0xcc)=Word(u+0xd4)=Bits(2);
        if (escort) Word(e+0x758)=P(motion);
        U offset=escort?0x7f0:0x7b0;
        for (U p:{u+offset,e+offset}) {
            Word(p)=Word(p+4)=p;Word(p+8)=Word(p+12)=Word(p+20)=p+24;Word(p+16)=p+40;
        }
        agent[2]=P(desc);desc[2]=desc[3]=desc[4]=Bits(1);
        Word(c+0x98)=escort?41:17;Word(c+0x124)=1;Word(c+0x13c)=~0u;
        Call(0x664000,{c+0x128,e+8});
        Word(P(bp)+0x11c)=Bits(1.5f);Word(w+0xc4)=Bits(5);
        Word(w+0x164)=P(priority);Word(w+0x168)=P(priority+10);
        priority[4]=P(priority+8);priority[5]=P(priority+9);priority[8]=1;
        Word(a+0xa0)=Call(0xefe00e,{},{4});
        Word(a+0xa4)=Word(a+0xa8)=Word(a+0xa0)+4;
        U task=Word(Word(a+0xa0))=Call(0xefe00e,{},{0x34});
        Check(Call(0x696820,{0,0,0,0,0,w},{task,a})==task);
        scan=Call(0x408e30,{0,0,0,0,task,a+0x54},{0});
    }
    ~Guard() {
        U list=u+0x8c8;
        Call(0x6eea60,{0,0,Word(list),0,Word(list+4)});
        Call(0x6323d0,{0,0,0,0,list});
        space.Remove(v+8);
    }
    void Begin(const GuardOrder& d) {
        Byte(c+0x14c)=0;
        Word(v+0xd8)=Bits(d.VelocityScale(escort));
        Word(u+0x154)=d.flying?16:1;
        Word(P(body)+0x218)=Bits(d.angle);Byte(P(body)+0x2d6)=d.flying;
        Word(P(body)+0x260)=Bits(d.Radius());
        if (escort) {
            Word(P(body)+0x250)=Bits(d.Radius());
            Word(P(body)+0x254)=Bits(5);
            Word(P(body)+0x258)=Bits(10);
        }
        Byte(w+0x10d)=1;Byte(w+0x10e)=d.solution;Word(w+0xa0)=0;
        Word(P(bp)+0x118)=Bits(d.Interval());Byte(P(bp)+0x123)=d.formation;
        Byte(P(bp)+0x122)=d.stationary;
        guard=Call(escort?0x6dc4d0:0x6e48f0,{},{P(parent),c+0x124});
        Check(guard && Word(u+(escort?0x7dc:0x79c))==e+4);
    }
    void Advance(const GuardOrder& d,U tick) {
        Word(P(sim)+0x920)=d.i*40+tick+10;
        auto p=d.Enemy(tick);
        std::memcpy(reinterpret_cast<void*>(v+0xcc),tick?reinterpret_cast<void*>(v+0xb0):&p,12);
        Point box[2]{{p.x-.5f,-1,p.z-.5f},{p.x+.5f,1,p.z+.5f}};
        space.Update(v+8,&p,box);
        contact[1]=d.Visible(tick)?b:0;
        Byte(v+0x18d)=d.Dead(tick);
        Byte(w+0x10c)=d.Enabled(tick);
        if (tick==12) Byte(w+0x10e)=1;
        commands.Tick();
        army.stage.Tick();
        U task=thread[4];
        Check(task!=P(parent));
        Show(Word(guard+0x24));Show(task!=guard?Word(task+0x24):255);
        Show(thread[5]);Show(Byte(P(thread)+0x18));Show(Word(guard+0x2c));
        Show((Word(u+0x31c)>>(escort?18:0))&1);Show(!!(Word(u+0x318)&8));
        Show((Word(u+0x8cc)-Word(u+0x8c8))/8);Show(Word(u+0x978));
        Show(Word(scan+0x14));Show(Byte(scan+0x18));
        Show(Word(a+0x68));Show(Word(a+0x88));Show(Word(w+0x5c));Show(Word(w+0xa0));
        Events();
    }
    void End() {
        if (thread[4]!=guard) Call(0x6bc4b0,{0,thread[4]},{1});
        Check(thread[4]==guard);
        Call(escort?0x6db050:0x6e0e80,{0,guard},{1});
        Live::End();
        if (escort) Check(!(Word(u+0x31c)&0x20000) && !Word(u+0x7dc));
        else Check(!(Word(u+0x318)&16) && !Word(u+0x79c));
    }
};
} // namespace orders
