#pragma once
#include "build_actor.h"
#include "sim_spawn.h"
#include "ref_view.h"
#include "../unittransfer_fixture.h"

namespace transfer {
struct Driver : OriginalBuild {
    using Spawn=spawn32::Capture;
    Army target{s};
    U methods[62]{},dest=P(&target);
    U proxy=s+0xac8,blocks[8]{},page[8][4]{};
    static float __thiscall Used(Army*) { return 0; }
    static void __thiscall Research(Army*,U) {}
    explicit Driver(const Trial& q) : OriginalBuild(q) {
        Check(!vm.Run(callbacks));
        Call(0x4fb060,{},{P(target.brain)});
        scripttask32::Attach(vm,P(target.brain),"receiver");
        std::memcpy(methods,army.methods,sizeof army.methods);
        methods[61]=P(reinterpret_cast<void*>(Research));army.vt=methods;
        target.methods[22]=P(reinterpret_cast<void*>(Used));
        target.methods[42]=0x80b750;target.methods[44]=0x80b780;
        Word(dest+8)=1;Word(dest+0x308)=Bits(q.Cap());Byte(dest+0x30c)=q.Ignore();
        for (U j=0;j<8;++j) blocks[j]=P(page[j]);
        Word(proxy)=P(&proxy);Word(proxy+0x10)=P(blocks);Word(proxy+0x14)=8;
        Word(P(bp[0])+0x650)=Bits(q.Cost());Word(P(bp[0])+0x524)=Bits(q.Mass());
        Word(P(bp[0])+0x520)=Bits(q.Energy());
        String(P(bp[0])+0x698,n%4!=2?"table":"");
        Byte(b+0x18d)=q.Dead();Byte(b+0x1a9)=q.Destroyed();Word(b+0x94)=Bits(q.HP());
        Word(b+0x154)=q.Layer();Word(b+0x310)=q.Experience();
        String(b+0x370,"");String(t+0x370,"fresh");
        Call(0x405770,{0,b+0x370},{P(q.Name()),U(std::strlen(q.Name()))});
        Byte(t+0x18d)=0;
        Word(t+0x94)=Bits(80);Word(t+0x98)=Bits(100);Word(t+0x310)=9;
        Byte(t+0x366)=n%7==3;
        Word(t+0x1b0)=dest;Word(t+0x19c)=P(bp[0]);
        Spawn::Install(t);
    }
    ~Driver() {
        Spawn::Reset();
        Call(0x4034a0,{0,b+0x370});Call(0x4034a0,{0,t+0x370});
        Call(0x4fb400,{},{P(target.brain)});
    }
    void Transfer(const Trial& q) {
        U next=Call(0x8795f0,{0,s},{q.Null()?0:b,dest});
        Check(next==(q.Succeeds()?t:0));
        if (next) {
            auto& d=Spawn::last;
            Check(d.army==dest && d.bp==P(bp[0]) && !d.builder && !d.data[0]);
            Show(d.flag24);Show(d.flag25);Show(d.mode);Show(d.flag30);
            Show(Bits(d.pose[4]));Show(Bits(d.pose[5]));Show(Bits(d.pose[6]));
        }
        Show(!!next);Show(Byte(b+0x1a9));
        Show(Word(proxy+0x1c));Show(page[0][0]==b+8);
        Show(Word(t+0x94));Show(Word(t+0x310));
        std::printf("[%s]",reftest::Data(*reinterpret_cast<reftest::Text*>(t+0x370)));
        for (auto* team:{&army,&target})
            for (auto* key:names) {
                U item=Call(0x64f9a0,{},{P(team->stats),P(key),0});
                Show(item?Word(item+0x24):0);
            }
    }
};
} // namespace transfer
