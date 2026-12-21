#pragma once
#include "attack_driver.h"
#include "../attackorder_fixture.h"

namespace orders {
using attackdriver::Byte;
using bvser32::Word;
struct Live : attackdriver::Original {
    scripttask32::Stage commands;
    U thread[7]{},parent[12]{},vt[2]{0x408130,P(reinterpret_cast<void*>(Resume))};
    U motion[0x100/4]{u},agent[0x100/4]{},c=P(cmd),oldVt;
    static U __thiscall Resume(void*) { return 1; }
    Live() : Original(lua) {
        Call(0x1070a20);
        oldVt=Word(u+8);Call(0x4fb060,{},{u+8});Word(u+8)=oldVt;
        scripttask32::Attach(state,u+8,"weapon");
        Word(c+0x34)=Word(c+0x38)=c+0x34;
        Word(c+0x98)=12;
        queue[4]=P(links);queue[5]=P(links)+8;
        Word(u+0x768)=P(agent);Word(u+0x758)=P(motion);
        Word(u+0xa0)=Bits(1);Byte(u+0x9af)=1;
        Word(v+0x154)=1;Word(v+0x19c)=P(body);Word(v+0x1ac)=P(sim);
        Word(v+0xa0)=Bits(1);
        Byte(w+0x10c)=Byte(w+0x10f)=1;
        Call(0x4084e0,{0,0,0,0,0,P(commands.data)},{P(thread)});
        Call(0x6d3ca0,{0,0,0,0,0,P(thread)},{P(parent),u,P(sim),0});
        parent[0]=P(vt);
    }
    ~Live() {
        Call(0x6d3e00,{},{P(parent)});
        Call(0x408570,{},{P(thread)});
        Call(0x4fb400,{},{u+8});
        Word(u+8)=oldVt;
    }
    void Target(const Order& d,U tick,bool ground) {
        auto p=d.Position(tick);
        std::memcpy(reinterpret_cast<void*>(v+0xb0),&p,12);
        std::memcpy(reinterpret_cast<void*>(v+0xcc),&p,12);
        Word(v+0xd8)=Bits(1);
        U t=c+0x124;
        Word(t)=ground?2:1;
        Call(0x664000,{t+4,ground?0u:v+8});
        std::memcpy(reinterpret_cast<void*>(t+12),&p,12);
        Byte(t+0x1c)=d.mobile && !ground;
        Word(t+0x18)=~0u;
    }
    void Begin(const Order& d) {
        Target(d,0,d.ground);
        Word(c+0x98)=d.formation?13:12;
        Byte(c+0x14c)=0;
        Word(u+0x154)=d.flying?16:1;
        Word(u+0xcc)=Word(u+0xd4)=d.stationary?Bits(2):0;
        Word(P(body)+0x218)=Bits(d.angle);
        Byte(P(body)+0x2d6)=d.flying;
        Byte(w+0x10d)=1;Byte(w+0x10e)=d.solution;
        Byte(w+0x10c)=1;
        Word(w+0xa0)=0;
        if (d.formation) Call(0x6bc340,{},{P(parent),c+0x124});
        else Call(0x6bc2b0,{},{P(parent),c+0x124,d.explicitWeapon?w:0});
    }
    void Advance(const Order& d,U tick) {
        auto p=d.Position(tick);
        std::memcpy(reinterpret_cast<void*>(v+0xcc),reinterpret_cast<void*>(v+0xb0),12);
        std::memcpy(reinterpret_cast<void*>(v+0xb0),&p,12);
        if (tick==9 && d.i%4==2) {
            Target(d,tick,!d.ground);
            Call(0x7f4820,{c});
        }
        if (tick==12) Byte(w+0x10e)=1;
        if (tick==15 && d.i%8==1) Byte(w+0x10c)=0;
        if (tick==18 && d.i%4!=0) Byte(v+0x18d)=1;
        commands.Tick();
        army.stage.Tick();
        U task=thread[4];
        Show(task!=P(parent)?Word(task+0x24):255);Show(thread[5]);Show(Byte(P(thread)+0x18));
        Show(parent[11]);Show(Byte(c+0x14c));Show(!!(Word(u+0x318)&8));
        Show(Word(a+0x68));Show(Word(a+0x88));Show(Word(w+0x5c));Show(Word(w+0xa0));
        Show(agent[0x38/4]);Show(agent[0x58/4]);Show(agent[0x5c/4]);
        Events();
    }
    void End() {
        if (thread[4]!=P(parent)) Call(0x6bc4b0,{0,thread[4]},{1});
        if (Byte(P(thread)+0x18)) Call(0x408830,{P(thread)});
        thread[5]=0;
        Check(thread[4]==P(parent));
        Byte(v+0x18d)=0;
        Show(Word(a+0x68));Show(Word(w+0x5c));Events();
    }
};
} // namespace orders
