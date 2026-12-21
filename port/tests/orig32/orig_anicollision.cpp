#include "anipose.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "entity_catch.h"
#include "../anicollision_fixture.h"

namespace anicollision {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Resource : scm32::Resource {
    Resource() { Check(Load("collider.scm")); }
    ~Resource() { Drop(); }
};
struct Original {
    static inline U type=0;
    Data d;
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1};
    unit32::Unit unit;
    std::uint16_t heights[25]{};
    U field[3]{P(heights),5,5},map[0x1578/4]{P(field)};
    U sim[0xb70/4]{0x1381b24},actor[6]{pose.p,0,0,0,P(actor)+16,P(actor)+16};
    U m=0,u=unit.Obj();

    static void Setup() {
        entitycatch32::CheckHandler(0x1451090,0x70fc74,0x70fc3f);
        scripttask32::Setup();
        scm32::Prepare();
        pose32::RegisterTypes();
        unit32::RegisterUnits(false,false,true);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x1075660,0x1075680,0x1075780,0x1075700,0x107fdd0,
                  0x10750f0,0x1075100,0x1075120,0x1075140,0x1075160,0x10751a0,0x10751b0,
                  0x10751c0,0x10751d0,0x10751e0,0x10751f0,0x107fdf0,0xb661b0}) Call(f);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        for (U f:{0x10756c0,0x1075740,0x1075750,0x1075760,0x1075770,0x70ebf0,0x70f7f0,
                  0x70ec20,0x70ebc0,0xb661b0}) Call(f);
        type=bptest::Describe(0x154a444,0x88);
        Check(Call(0x70e990)==type && Call(0x70f7b0)==type && Call(0x70fdc0)==0x1577d44);
        U ops[26]{};
        for (U f:{0x70f7d0,0x70f850,0x70f860}) Call(f,{P(ops)});
        for (U i:{18u,20u,21u,23u}) Check(ops[i]==Word(type+4*i));
        U temp[0x88/4]{},ref[2]{};
        Call(0x70f930,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Call(0x70f9b0,{},{P(temp)});
        Call(0x70ec50,{0,0,0,0,P(temp)});
        Call(0x70eca0,{0,P(temp)});
        Call(0x70f910,{},{0});
    }
    static void Done() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x70eb50,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4 && !Word(0x18dac34));
        for (U f:{0x10aa350,0x10aa2f0,0x10aa2d0,0x10aa660,0x10aa780,0x10aa720,
                  0x10aa690,0x10aa6c0,0x10aa5d0,0x10aa570,0x10aa4b0,0x10aa240,0x10aa600,0x10a4040}) Call(f);
        pose32::UnregisterTypes();
        scripttask32::Finish();
    }
    explicit Original(Data in):d(in) {
        Call(0x795830,{u});
        Word(u)=0x13759e4;
        Call(0x4fb060,{},{u+8});
        unit32::SetupEntity(u+8,true);
        Word(P(sim)+0x8dc)=P(vm.wrapper);
        Word(P(sim)+0x8d0)=P(map);
        Word(u+0x1ac)=P(sim);
        Word(u+0x82c)=P(actor);
        auto q=d.Facing();auto p=d.Origin();
        std::memcpy(reinterpret_cast<void*>(u+0xa0),&q,16);
        std::memcpy(reinterpret_cast<void*>(u+0xb0),&p,12);
        d.Fill(heights);
        Word(P(map)+0x1534)=d.Water();
        Word(P(map)+0x1538)=Bits(d.Level());
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,u,Lookup(0x1541984));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,reading,P(actor),Lookup(0x154a9e4));
    }
    U New() {
        U ref[2]{},other[2]{};
        Call(0x70f870,{},{P(ref)});
        Check(ref[0] && ref[1]==type && Call(0x70ff30,{},{P(ref)})==ref[0]);
        Call(0x70e9d0,{0,ref[0]+16},{P(other)});
        Check(ref[0]==other[0] && ref[1]==other[1]);
        return ref[0];
    }
    void Save(FILE* f) {
        Writer a(f);
        Bind(a,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=d.Flag(2);
        Word(x+0x80)=d.Flag(3)?u:0;
        Call(0x70e9f0,{x});
        Call(0x70ea30,{x,d.Flag(1)});
        for (U j=0;j<4;++j) {
            U record[]{j,d.k*513u+j*0x8000u};
            Call(0x713c00,{x+0x50,0,P(record)});
        }
        if (!d.Flag(0)) Call(0x70ea00,{0,x});
        if (d.k%3==0) a.Write(type,reinterpret_cast<void*>(x));
        else Call(d.k%3==1?0x70fa30:0x70fdf0,{x},{P(&a)});
        Call(0x70f910,{},{x});
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if (d.k%3==0) a.Read(type,reinterpret_cast<void*>(x));
        else Call(d.k%3==1?0x70fa20:0x70fde0,{x},{P(&a)});
        Check(Word(x+0x80)==(d.Flag(3)?u:0) && Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Byte(x+0x84)==d.Flag(0) && Byte(x+0x85)==d.Flag(1));
        Check(Word(x+0x54)-Word(x+0x50)==32);
        for (U j=0;j<4;++j) Emit(Word(Word(x+0x50)+8*j+4));
        Call(0x710260,{0,x+16},{1});
    }
    void Create() {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,"unit={}");
        scripttask32::Attach(vm,u+8,"unit");
        blueprint32::Run(vm,start);
        m=actor[5]-0x44;
        Check(m==actor[4]-0x44 && Word(m+0x80)==u && Word(m+0x4c)==99 && Word(m+0x54)-Word(m+0x50)==24);
        Word(Word(m+0x50)+4)=0xa0408000;
        if (d.Flag(4)) Word(Word(m+0x50)+12)&=~0x8000;
    }
    void Tick(U j) {
        if (auto* source=Action(j)) blueprint32::Run(vm,source);
        for (U i=0;i<3;++i) {
            U bone=pose32::Bone(pose.p,Word(Word(m+0x50)+8*i));
            auto p=d.Bone(j,i);
            std::memcpy(reinterpret_cast<void*>(bone+16),&p,12);
            Byte(bone+0x60)&=~1;
            if (!j) floats::Print(CallF(0x70e960,{P(&p)}));
        }
        Call(0x70edd0,{0,m});
        Emit(Byte(m+0x84));Emit(Byte(m+0x85));
        for (U i=0;i<3;++i) Emit(Word(Word(m+0x50)+8*i+4));
        Check(vm.Top()==0);
    }
    void Finish() {
        blueprint32::Run(vm,"moho.manipulator_methods.Destroy(detector)");
        Check(actor[4]==P(actor)+16 && actor[4]==actor[5]);
        std::printf(" %s",blueprint32::Result(vm).c_str());
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace anicollision
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return anicollision::Cases<anicollision::Original>(argc,argv,"anicollision32.tmp");
}
