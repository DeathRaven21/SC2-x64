#pragma once
#include "factoryline.h"
#include "unit_economy_lua.h"
#include "unit_command.h"
#include "../factoryqueue_fixture.h"

namespace production {
using bvser32::Word;
using nav32::Byte;
struct Driver : Original {
    alignas(8) U commandData[0xcd0/4]{};
    U commands=P(commandData);
    Driver() {
        for (U f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0x107d410}) Call(f);
        rates32::Register(vm);
        blueprint32::Run(vm,setupQueue);
    }
    void Test(const Sample& sample) {
        Produce(Plan{},sample.type,[]() {},[](U) {});
    }
    template<class Prepare,class Inspect>
    void Produce(const Plan& plan,U type,Prepare prepare,Inspect inspect) {
        Call(0xb428a0,{0,0,0,0,P(&world)});Call(0xb7f3f0,{sim+0x58});
        Word(sim+0x9d0)=commands;
        Check(Call(0x7eb8f0,{},{commands,sim})==commands);
        instant[1]=plan.instant;
        Byte(b+0x695)=plan.rally;
        Word(b+0x514)=Raw(1.25f);Word(b+0x518)=Raw(6);Word(other+0x5d8)=1;
        Word(b+0x500)=Raw(plan.rate);
        Word(other+0x504)=Raw(plan.time);Word(other+0x7b4)=type;
        Word(other+0x520)=Raw(plan.energy);Word(other+0x524)=Raw(plan.mass);
        economy[14]=economy[15]=0;
        prepare();
        spawn32::Creation data{};
        data.army=P(&army);data.bp=b;data.pose[0]=1;data.pose[4]=12;data.pose[5]=4;data.pose[6]=plan.originZ;
        data.flag24=1;data.flag25=1;data.mode=1;data.flag30=1;
        U builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
        Check(builder && Word(builder+0x85c));Show(Word(builder+0x198));
        U rally=Call(0x657db0,{0,Word(builder+0x85c)},{0});
        Check(bool(rally)==plan.rally);
        if (rally) {
            Show(Word(rally+0x40));Show(Word(rally+0x98));
            Show(Word(rally+0xa4));Show(Word(rally+0xa8));Show(Word(rally+0xac));
        }
        unitspawn::Set selection;
        selection.items[0]=builder+8;selection.finish+=4;
        cmd32::Command order(9);
        order.values[0]=plan.id;order.values[20]=other;
        order.values[28]=order.values[29]=plan.quantity;
        U command=Call(0x7ff010,{0,P(&order),P(&selection)},{sim,1});
        U queue=Word(builder+0x75c);
        Check(command && Word(Word(queue+16))==command+4);
        auto& output=sets[1];
        for (U i=0;i<plan.buildTicks;++i) {
            if (i==plan.funded) {
                economy[14]=Raw(plan.availableEnergy);economy[15]=Raw(plan.availableMass);
            }
            if (plan.cancel && output.finish!=output.start) Call(0x7fafc0,{},{queue});
            Call(0x79df40,{},{builder});
            Call(0x408ec0,{0,normal});
            Show(economy[14]);Show(economy[15]);Show(Byte(command+0x14b));Show(Word(command+0xe4));
            Show(Byte(builder+0x9a9));Show((output.finish-output.start)/4);
            for (U it=output.start;it!=output.finish;it+=4) {
                U item=Word(it)-8;Check(Word(item+0x774)==builder+4);
                U mq=Word(item+0x75c);
                bool queued=Word(mq+16)!=Word(mq+20);
                Check(!queued || Word(Word(mq+16))==rally+4);
                Show(queued);Show(bool(Word(item+0x31c)&0x200));
                Show(Word(item+0x198));Show(Byte(item+0x18c));Show(Word(item+0xdc));
            }
            if (Word(queue+16)==Word(queue+20)) break;
        }
        Check((output.finish-output.start)/4==(plan.cancel?1:plan.quantity) && Word(queue+16)==Word(queue+20));
        Show(Word(command+0xec));Show(Word(command+0xe8));
        inspect(Word(output.start)-8);
        while (output.start!=output.finish) {
            U item=Word(output.start)-8;Check(bool(Byte(item+0x18c))==plan.cancel);
            Call(0x795810,{0,item},{1});
        }
        Call(0x795810,{0,builder},{1});
        Check(economy[31]==P(economy+31) && Word(head)==head);
        Call(0x408ec0,{0,stage});Call(0x408ec0,{0,normal});
        for (auto& stage:army.stages) stage.Tick();
        Call(0x7f3070,{0,command},{1});
        if (rally) Call(0x7f3070,{0,rally},{1});
        Call(0x7eb9a0,{},{commands});
        Call(0xb42900,{0,0,0,0,0,P(&world)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace production
