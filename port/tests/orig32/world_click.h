#pragma once
#include "world_idle.h"
#include "spatialtree.h"
#include "console.h"
#include "../worldclick_fixture.h"

namespace worldselect {
struct Click : Input {
    using Input::Input;
    U armies[2][0x220/4]{},list[2]{P(armies),P(armies[1])},clients[2]{};
    U entries[3][2]{},extra[104][2]{},visible[10]{},vtCamera[46]{},camera[4]{P(vtCamera),0,P(visible),P(visible)};
    static U __thiscall Visible(U* self) { ++self[1];return P(self+2); }
    void Include(U unit) {
        if (unit) Word(camera[3])=unit+8;
        camera[3]+=8;
    }
    static inline U signals=0;
    static int __stdcall Signal(U event) { VerifyInput(event==901);++signals;return 1; }
    void DriverProbe(U trial) {
        local32::Driver d{P(send),901};
        d.Set(1,1990+trial,0);
        d.memory[0xc8/4]=~0u;
        clients::ticks=0x123456789;
        signals=0;
        for (int index:{-1,0,0,1,-1}) {
            Call(0x868f60,{0,d.Address()},{U(index)});
            Show(d.memory[0xc8/4]);Show(signals);Show(U(d.Pending()));Show(U(d.Pending()>>32));
            if (index==0 || (trial&1)) d.Set(1,1990+trial,0);
        }
    }
    void Begin(const ClickPlan& p) {
        const U v=view.Address();
        Word(v+0x408)=P(list);Word(v+0x40c)=P(list+2);
        Word(v+0x4c0)=p.Focus();
        Word(v+0x4b8)=p.Client();
        Word(driver.Address()+0xc8)=~0u;
        Byte(v+0x4c8)=p.AllowChange();
        Byte(v+0x4bf)=p.AllowDefeated();
        Byte(v+0x530)=p.Debug();
        Byte(0x18cad3d)=p.Alt();
        Byte(0x18cad3e)=p.Anything();
        vtCamera[45]=P(reinterpret_cast<void*>(Visible));
        for (U j=0;j<2;++j) {
            Word(list[j])=j;
            Byte(list[j]+0x1e0)=p.Defeated(j);
            clients[j]=p.Controls(j);
            Word(list[j]+0x148)=P(clients+j);
            Word(list[j]+0x14c)=P(clients+j+1);
        }
        U db=v+0x68;
        Call(0x532a30,{},{db});
        Call(0x532bf0,{0,256,0,0,db},{256});
        for (U pos=Word(db+4);pos!=Word(db+8);pos+=4)
            if (Word(pos)) tree::Original::InitMasks(tree::Ptr(Word(pos)));
        for (U j=0;j<3;++j) {
            U u=units[j].Address();
            Word(u+0x1a8)=p.Id(j);
            if (p.Army(j)<2) Word(u+0x180)=list[p.Army(j)];
            Byte(u+0x15c)=p.Built(j);
            Word(u+0x24c)=p.State(j);
            U layer=p.Indexed(j)?0x100:0x200;
            float x=48.f+20*j;
            tree::Box bounds{{x,0,24},{x+3,3,28}};
            if (p.n%5) Call(0x532830,{layer,u,0,0,P(entries[j])},{db,P(&bounds)});
            else Call(0x532710,{P(entries[j])},{db,u,layer});
            if (p.Visible(j)) Include(u);
        }
        if (p.n%67==0) for (auto& e:extra) Call(0x532710,{P(e)},{db,units[0].Address(),0x100});
        Include(0);
        if (p.Visible(1)) Include(units[1].Address());
    }
    void Target(U j) {
        U u=j<3?units[j].Address():0;
        Call(0xab4ff0,{view.Address()+0x51c,u});
        Show(Call(0xc107a0,{0,0,0,0,view.Address(),u})&255);
    }
    void Request(int index) {
        Show(Call(0xa8c9e0,{U(index),view.Address()})&255);
        Call(0xa8c980,{0,view.Address(),0,0,U(index)});
        Show(Word(driver.Address()+0xc8));
    }
    void Act(bool twice,U keys) {
        if (twice) Call(0xc10c40,{},{view.Address(),P(camera),keys});
        else Call(0xc10860,{},{view.Address(),keys});
        Show(Word(driver.Address()+0xc8));
        Show(camera[1]);
        Show(Word(Selection()+8));
        U mask=0,head=Word(Selection()+4);
        for (U pos=Word(head);pos!=head;Call(0x74dd60,{0,0,P(&pos)}))
            for (U j=0;j<3;++j) if (Word(pos+16)==units[j].Address()+8) mask|=1u<<j;
        Show(mask);
    }
    void End() {
        Call(0xab4ff0,{view.Address()+0x51c,0});
        for (auto& e:extra) if (e[0]) Call(0x5328a0,{P(e)});
        for (auto& entry:entries) Call(0x5328a0,{P(entry)});
        Call(0x532ae0,{},{view.Address()+0x68});
    }
};
} // namespace worldselect
