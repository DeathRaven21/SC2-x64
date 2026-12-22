#include "child_plan.h"
#include "../airplan_fixture.h"
#include <memory>

namespace commandplan {
struct Cargo {
    inline static std::unique_ptr<unit32::Unit> passenger;
    static void Start() {
        rootplan32::Register();
        Require(Call(0x909810,{0x12f})==0x12f); // single RET beside the ability helpers
        passenger=std::make_unique<unit32::Unit>();
        for (U fn:{0x1084480,0x10844a0,0xb661b0}) Call(fn);
        for (U desc:{0x1539198,0x1562e78,0x1546cf8,0x153fe38,0x15419e0}) Require(Lookup(desc));
    }
    static void Finish() {
        passenger.reset();
        for (U fn:{0x10b7160,0x10b7150}) Call(fn);
        rootplan32::Finish();
    }
    template<class A> static void Bind(A& a,bool read) {
        cmdlist32::Bind(a,read,passenger->Obj(),Lookup(0x1541984));
    }
};
struct Maneuvers {
    inline static constexpr Descriptor descriptions[]{
        {0x1562acc,0x54,0x1387adc,0,0,0x902ac0,0x902100,0x902bc0,0x902c10,
         0x902a10,0x9029f0,0x902970},
        {0x1562d18,0xa0,0x1387bdc,0,0,0x905d60,0x903240,0x9060b0,0x906260,
         0x905c80,0x905c20,0x905aa0,false,false,0,false,true},
        {0x1562d40,0x5c,0x1387c28,0,0,0x905e80,0x904de0,0x906130,0x906280,
         0x905ca0,0x905c40,0x905b20,false,false,0,false,true},
        {0x1562d6c,0x48,0x1387c74,0,0,0x905fb0,0x905990,0x9061b0,0x9062a0,
         0x905cc0,0x905c60,0x905ba0,true},
        {0x1562e4c,0xa0,0x1387ddc,0,0,0x90a1a0,0x909750,0x90a290,0x90a2e0,
         0x90a100,0x90a0e0,0x90a060}
    };
    static void Register() {
        squad32::CheckHelper(0x18e835c,0x902100,0x902110,0x902130,0x902990,0x902160,0x902190);
        squad32::CheckHelper(0x18e843c,0x903240,0x903250,0x903270,0x905ac0,0x9032a0,0x9032d0);
        squad32::CheckHelper(0x18e84b4,0x904de0,0x904df0,0x904e10,0x905b40,0x904e40,0x904e70);
        squad32::CheckHelper(0x18e852c,0x905990,0x9059a0,0x9059b0,0x905bc0,0x9059e0,0x905a10);
        squad32::CheckHelper(0x18e854c,0x909750,0x909760,0x909780,0x90a080,0x9097b0,0x9097e0);
        for (U fn:{0x1083820,0x1083840,0x1083890,0x10838b0,0x10838f0,0x1083910,0x1083950,0x1083970,
                   0x10839d0,0x10839f0,0xb661b0}) Call(fn);
    }
    static void Finish() {
        for (U fn:{0x10b6130,0x10b60d0,0x10b6060,0x10b6000,0x10b5fd0,0x10b5f70,0x10b5f40,0x10b5ee0,
                   0x10b5e90,0x10b5e30}) Call(fn);
    }
    template<class SlotFn,class Link>
    static void Fields(U p,Case d,bool read,SlotFn slot,Link link) {
        auto number=[&](U offset,U k) {
            float value=Number(d,k);
            U bits;
            std::memcpy(&bits,&value,4);
            slot(offset,bits);
        };
        auto flag=[&](U offset,U k) {
            auto& b=*reinterpret_cast<unsigned char*>(p+offset);
            if (read) Require(b==d.Flag(k));
            else b=d.Flag(k);
        };
        if (d.Kind()==0) {
            flag(0x40,5);
            for (U i=0;i<4;++i) number(0x44+4*i,i);
        } else if (d.Kind()==1) {
            for (U i=0;i<9;++i) number(0x40+4*i,i);
            for (U i=0;i<5;++i) flag(0x64+i,i+4);
            number(0x6c,9);
            number(0x70,10);
            U first=Word(p+0x80),entity=Cargo::passenger->Entity();
            if (!read && d.Flag(1)) {
                Word(first)=entity;
                Word(p+0x84)=first+4;
            } else if (d.Flag(1)) Require(Word(p+0x84)==first+4 && Word(first)==entity);
            else Require(Word(p+0x84)==first);
        } else if (d.Kind()==2) {
            for (U i=0;i<3;++i) number(0x40+4*i,i);
            link(0x4c,0);
            // Keep the gate link through save/load. Mark it dead so the
            // destructor does not schedule a reset on a synthetic army.
            if (U weak=Word(p+0x4c)) Word(weak+0x188)|=256;
            slot(0x54,d.i/5%6);
            for (U i=0;i<3;++i) flag(0x58+i,i+4);
        } else if (d.Kind()==3) {
            link(0x40,0);
        } else {
            link(0x40,1);
            if (read) Require(squad32::Text(p+0x48)==d.Id(0));
            else squad32::Text(p+0x48,d.Id(0));
            U set=p+0x68,ptr=Word(set+16),mask=1u<<(d.i/5%31);
            if (read) Require(!Word(set+8) && Word(set+20)==ptr+4 && Word(ptr)==mask);
            else {
                Word(set+20)=ptr+4;
                Word(ptr)=mask;
            }
            slot(0x90,d.i%257-93);
            slot(0x94,0xa3000000u+d.i);
            slot(0x98,d.Flag(5));
        }
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using Test=commandplan::Original<commandplan::Maneuvers,commandplan::Cargo>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):1280,"travelplan32.tmp");
}
