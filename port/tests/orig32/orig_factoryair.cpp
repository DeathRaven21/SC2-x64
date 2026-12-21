#include "factorymove.h"
#include "../factoryair_fixture.h"

namespace factoryair {
struct AirRun : Run {
    U elevation[2]{P(vt),Raw(1)},look[2]{P(vt),Raw(1)};
    U options[4]{P(var),P(instant),P(elevation),P(look)};
    U aircraft[8]{},bits=2;
    static inline U category=0;
    static U __thiscall Lookup(unitspawn::Rules* rules,const char* name) {
        if (!std::strcmp(name,"AIR")) return category;
        return unitspawn::Rules::Lookup(rules,name);
    }
    AirRun() {
        for (U f:{0x1098040,0x1098090,0x107ab40,0x107a7d0,0x107a830,0x107a890,0x107a8f0}) Call(f);
        aircraft[0]=P(&rules);aircraft[4]=P(&bits);aircraft[5]=P(&bits)+4;
        category=P(aircraft);rules.methods[50]=P(reinterpret_cast<void*>(Lookup));
        Word(0x18df270+12)=2;Word(0x18df6ec+12)=3;
        Word(sim+0x9fc)=P(options);Word(sim+0xa00)=P(options)+16;
        physics[1]=Raw(-4.9f);physics[3]=Raw(.988f);
    }
    void Configure(const Flight& values) {
        Prepare(values);
        Word(other+0xa8)=1;
        auto air=other+0x2d4;
        Byte(air+2)=1;Byte(air+7)=values.winged;
        Word(air+0x60)=Raw(values.cruise);Word(air+0x64)=Raw(values.low);Word(air+0x8c)=Raw(values.maxTurn);
        Word(air+0x7c)=Raw(values.startTurn);Word(air+0xc)=Raw(values.bankFactor);
        Word(air+0x68)=Raw(values.lift);
        Byte(air)=values.forward;Word(air+0x38)=Raw(values.combatTurn);
        Word(air+0x84)=Raw(values.tight);Word(air+0x88)=Raw(values.hoverHeight);
        Word(other+0x744)=Raw(values.groundOffset);
        Word(other+0x7a0)=Raw(values.wobble);Word(other+0x7a4)=Raw(values.wobbleSpeed);
        std::memcpy(&Word(other+0xb0),values.hull,sizeof values.hull);
        Call(0x55f5e0,{0,other});
        Call(0x592070,{0,air,other+0x724},{other});
        std::memcpy(&Word(air+0x40),values.gain,sizeof values.gain);
        Word(other+0x738)=Raw(values.elevation);Byte(other+0xde)=16;
    }
    void Fly(U u) {
        U queue=Word(u+0x75c),m=Word(u+0x758),a=Word(u+0x768),nav=Word(u+0x858);
        Check(Byte(u+0x9af) && m && a && nav && Word(queue+16)!=Word(queue+20));
        blueprint32::Run(vm,"release()");
        auto command=Word(Word(queue+16))-4;
        float x,z;
        std::memcpy(&x,&Word(command+0xa4),4);std::memcpy(&z,&Word(command+0xac),4);
        Show(Raw(x));Show(Raw(z));
        for (U i=0;i<512;++i) {
            Advance(u);
            Show(Word(queue+16)!=Word(queue+20));Show(Word(nav+0x60));
            Show(Word(a+0x28));Show(Byte(a+0x40)&1);Show(Byte(a+0x18)&3);
            Show(Word(u+0x154));Show(Word(m+0x7c));Show(Word(m+0x80));
            Show(Word(m+0x84));Show(Word(m+0xac));
            for (U off:{0xb0,0xb4,0xb8,0xa0,0xa4,0xa8,0xac}) Show(Word(u+off));
            for (U off:{0x30,0x38,0x50,0x48}) Show(Word(m+off));
            Show(Word(u+0x8a0));
            if (Word(queue+16)==Word(queue+20)) break;
        }
        Check(Word(queue+16)==Word(queue+20) && !Word(nav+0x60));
        Check(Word(a+0x28)==5 && Word(u+0x154)==16);
        float px,pz;
        std::memcpy(&px,&Word(u+0xb0),4);std::memcpy(&pz,&Word(u+0xb8),4);
        float dx=px-x,dz=pz-z;
        Check(dx*dx+dz*dz<1.f);
        Show(Raw(dx*dx+dz*dz));
    }
    void Test(const Sample&) {
        Flight values;
        Produce(values,values.type,[&]() { Configure(values); },[&](U u) { Fly(u); });
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});Word(sim+0x92c)=P(&group);
    }
};
} // namespace factoryair
int main(int argc,char** argv) {
    factorymove::ReadCount(argc,argv);
    return RunSpawnFixture<factoryair::AirRun>(argc,argv);
}