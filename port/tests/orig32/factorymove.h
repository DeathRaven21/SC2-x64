#pragma once
#include "factoryqueue.h"
#include "navwave_driver.h"
#include "../factorymove_fixture.h"

namespace factorymove {
struct Run : Driver {
    U manager=0,previousSim=Word(Word(vm.Get())+0x22c);
    Run() {
        navwave::Setup();
        Word(Word(vm.Get())+0x22c)=sim; // 0xecd710 in 0x6d3e60
        Call(0x408d00,{sim+0x96c});
        Call(0xb58b20,{0,P(extra.data())+0x280b8});
        blueprint32::Run(vm,prepare);
        if (supplied) blueprint32::Run(vm,useRates);
    }
    ~Run() {
        Word(Word(vm.Get())+0x22c)=previousSim;
        Call(0x408d40,{},{sim+0x96c});
    }
    void Prepare(const Scenario& s) {
        Word(sim+0x920)=0;
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        Word(sim+0x92c)=P(&manager);
        for (U layer=0;layer<=s.Field();++layer) {
            auto bytes=[&](U f) {
                auto grid=Word(Word(Call(f,{32,32},{P(&manager),layer})));
                return reinterpret_cast<void*>(Word(grid+12));
            };
            std::memcpy(bytes(0xb4dbb0),s.costs,sizeof s.costs);
            std::memset(bytes(0xb4dc70),1,sizeof s.costs);
        }
        Call(0xb4db90,{P(&manager)});
        Word(b+0x514)=Raw(s.x);Word(b+0x518)=Raw(s.z);
        Word(other+0xdc)=0x10101;Word(other+0xe4)=Raw(-50);Word(other+0xe8)=Raw(50);
        Word(other+0x754)=Raw(s.accel);Word(other+0x758)=Raw(s.brake);
        Word(other+0x760)=Raw(s.speed);Word(other+0x79c)=Raw(s.turn);
        Word(other+0x74c)=Raw(-.1f);Word(other+0x75c)=Raw(1);Word(other+0x764)=Raw(s.reverse);
        Word(other+0x768)=Raw(s.steer);
        Word(other+0x778)=Raw(.5f);Word(other+0x77c)=Raw(.2f);Word(other+0x780)=Raw(s.threshold);
        Word(other+0x794)=Raw(s.turnFacing);Word(other+0x798)=Raw(s.turnRadius);
        Word(other+0x7b8)=s.pushClass;Byte(other+0x7bc)=s.push;
        Byte(other+0x7bd)=s.soft;Byte(other+0x7c0)=s.rotate;
        Word(other+0x408)=Raw(s.health);Word(other+0x40c)=Raw(s.maxHealth);
        Word(other+0x86c)=Raw(s.friction);Word(other+0x870)=Raw(s.repulse);
        Word(other+0x874)=Raw(s.radius);Word(other+0x878)=Raw(s.range);
        Word(other+0x87c)=Raw(s.goal);Byte(other+0x885)=1;Byte(other+0x887)=s.ignore;
        if (water) {
            map[0x1534/4]=1;map[0x1538/4]=Raw(9);
            Byte(0x18ca50d)=1;
            s.FillWater(samples);
            Byte(b+0xde)=8;Byte(other+0xde)=s.Layers();
            Word(other+0x728)=Raw(s.reverseDistance);Word(other+0x72c)=Raw(s.bank);
            Word(other+0x730)=Raw(s.catchUp);Word(other+0x734)=Raw(s.diveSpeed);
            Word(other+0x738)=Raw(s.elevation);Word(other+0x74c)=Raw(s.layerOffset);
            Word(other+0x750)=Raw(s.transition);Word(other+0x778)=Raw(s.rollDamping);
            Word(other+0x77c)=Raw(s.rollStability);Word(other+0x7a0)=Raw(s.wobble);
            Word(other+0x7a4)=Raw(s.wobbleSpeed);Byte(other+0x7bf)=s.rotateBody;
        }
        if (supplied) {
            Word(b+0x4f8)=Raw(s.energyScale);Word(b+0x4fc)=Raw(s.massScale);
            Word(b+0x508)=Raw(s.scale);Word(b+0x374)=Raw(s.delay);Word(b+0x378)=Raw(s.rolloff);
            Category(b+0x3a8);Word(b+0x3a8+8+24)=s.excluded?2:0;
        }
    }
    void Advance(U u) {
        U tick=++Word(sim+0x920);
        army.stages[0].Tick();
        Call(0x408ec0,{0,normal});Call(0x408ec0,{0,sim+0x96c});
        Call(0xb42330,{world},{Raw(.1f)});
        Call(0xb4d9c0,{},{manager,tick});
        Call(0x408ec0,{0,stage});
        Call(0x75e9d0,{},{u+8});
    }
    void Follow(U u) {
        U queue=Word(u+0x75c),m=Word(u+0x758),a=Word(u+0x768),nav=Word(u+0x858);
        Check(m && a && nav && Word(queue+16)!=Word(queue+20));
        blueprint32::Run(vm,"release()");
        for (int i=0;i<(water?512:160);++i) {
            Advance(u);
            Show(Word(queue+16)!=Word(queue+20));Show(Word(nav+0x60));
            Show(Word(a+0x28));Show(Byte(a+0x40)&1);Show(Byte(a+0x18)&3);
            if (water) Show(Word(u+0x154));
            Show(Word(m+0x7c));Show(Word(m+0xac));
            for (U off:{0xb0,0xb4,0xb8,0xa0,0xa4,0xa8,0xac}) Show(Word(u+off));
            Show(Word(m+0x30));Show(Word(m+0x38));
            if (Word(queue+16)==Word(queue+20)) break;
        }
    }
    void Test(const Sample&) {
        Scenario s;
        Produce(s,s.type,[&]() { Prepare(s); },[&](U u) { Follow(u); });
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});Word(sim+0x92c)=P(&group);
    }
};
} // namespace factorymove