#pragma once
#include "unitspawn.h"
#include "commandtask.h"
#include "../factoryline_fixture.h"

namespace factoryline {
using bvser32::Word;
using nav32::Byte;

static U __thiscall Value(U p) { return p+4; }
struct Original : unitspawn::Original {
    U economy[33]{},part[0x940/4]{},other=P(part);
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},instant[2]{P(vt)};
    U settings[2]{P(var),P(instant)};
    unitspawn::Set sets[2];
    static inline U econPtr=0;
    static U __thiscall Economy(unitspawn::Army*) { return econPtr; }
    static void Category(U p) {
        U set=p+8;
        Word(set+8)=Word(set+20)=set+24;Word(set+12)=set+28;
        Word(set+16)=set+32;Word(set+24)=2;
    }
    Original() {
        Check(!vm.Run(buildScript));
        Check(Call(0x8a2f60,{P(economy)})==P(economy));economy[0]=sim;economy[1]=0;
        Call(0xb5a790,{P(extra.data())+0x50160,32},{32});
        econPtr=P(economy);army.methods[9]=P(reinterpret_cast<void*>(Economy));
        Word(P(&army)+0x2f4)=P(sets);Word(P(&army)+0x2f8)=Word(P(&army)+0x2fc)=P(sets+2);
        Category(P(&army)+0x1c0);
        Word(0x18dd01c+12)=0;Word(0x18d8b80+12)=1;
        Word(sim+0x9fc)=P(settings);Word(sim+0xa00)=P(settings)+8;
        rules.mask=1u<<unitspawn::Key("FACTORY");
        Word(b+0x8e8)=P(weapons);Word(b+0x200)=Word(b+0x204)=P(rawStates);
        Word(b+0x4f8)=Word(b+0x4fc)=Word(b+0x508)=Raw(1);
        std::memcpy(part,bp,sizeof part);
        spawn32::SetText(other+8,"output");
        Word(other+0x5c)=1;Word(other+0x650)=Raw(1);
        Word(b+0x55c)=b;Word(b+0x560)=b+28;
        Category(b+0x578);
    }
    ~Original() {
        Call(0xb5a800,{0,P(extra.data())+0x50160});Call(0x8a31b0,{0,P(economy)});
    }
    void Test(const Sample& sample) {
        Order order;
        Call(0xb428a0,{0,0,0,0,P(&world)});Call(0xb7f3f0,{sim+0x58});
        instant[1]=order.instant;
        Word(b+0x500)=Raw(order.rate);Word(b+0x374)=Raw(order.delay);
        Word(other+0x504)=Raw(order.seconds);Word(other+0x7b4)=sample.type;
        spawn32::Creation data{};
        data.army=P(&army);data.bp=b;data.pose[0]=1;data.pose[4]=12;data.pose[5]=4;data.pose[6]=12;
        data.flag24=1;data.flag25=1;data.mode=1;data.flag30=1;
        U builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
        Check(builder && Word(builder+0x85c));Show(Word(builder+0x198));
        command32::Task parent{};
        parent.Init();parent.unit=builder;parent.sim=sim;
        U task=Call(0x6c5940,{},{P(&parent),other,0,0}),built=0;
        for (U i=0;i<24;++i) {
            bool active=order.Active(i);
            if (bool(Byte(builder+0x9a9))!=active) Call(0x79dd50,{0,active,builder});
            Call(0x79df40,{},{builder});Show(Word(builder+0x828));
            if (order.Busy(i)) Word(builder+0x318)|=1u<<13;
            else Word(builder+0x318)&=~(1u<<13);
            int result=int(Call(0x6c5350,{0,task}));
            Show(result);Show(Word(task+0x24));
            Check(sets[1].finish==sets[1].start+4);
            built=Word(sets[1].start)-8;Check(Word(built+0x774)==builder+4);
            Show(Word(built+0x198));Show(Byte(built+0x18c));Show(Word(built+0xdc));
            Show(Word(built+0x94));Show(Word(builder+0x330));
            Show(Word(builder+0x78c)==built+12);Show(Word(built+0x758)!=0);Show(Word(built+0x768)!=0);
            if (result<0) break;
        }
        Check(Word(task+0x24)==4 && built && !Byte(built+0x18c));
        Call(0x6c4cd0,{0,task},{1});Show(parent.result);Show(Word(Call(0x7a3d10)+0x24));
        Call(0x795810,{0,built},{1});Call(0x795810,{0,builder},{1});
        Check(economy[31]==P(economy+31) && Word(head)==head);
        Call(0x408ec0,{0,stage});Call(0x408ec0,{0,normal});
        for (auto& stage:army.stages) stage.Tick();
        Call(0xb42900,{0,0,0,0,0,P(&world)});parent.Drop();
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace factoryline
