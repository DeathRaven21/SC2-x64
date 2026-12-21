#include "anipose.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "../boneentity_fixture.h"

namespace boneentity {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Resource : scm32::Resource {
    Resource() { Check(Load("attached.scm")); }
    ~Resource() { Drop(); }
};
struct Original {
    static inline U type=0;
    Data d;
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1};
    unit32::Unit unit;
    unit32::Entity target;
    U e=target.Obj(),bp[0x2e0/4]{};
    U sim[0xb70/4]{0x1381b24},actor[6]{pose.p,0,0,0,P(actor)+16,P(actor)+16};
    U m=0,u=unit.Obj();

    static void Setup() {
        scripttask32::Setup();
        scm32::Prepare();
        pose32::RegisterTypes();
        unit32::RegisterUnits(false,false,true);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x1075660,0x1075680,0x1075780,0x1075700,0x107fdd0,
                  0x106f500,0x1074eb0,0x1074ec0,0x1074ff0,0x1074fd0,0x1074ee0,0x1074f00,
                  0x1074f20,0x1074f40,0x1074f80,0x1074f90,0x1074fa0,0x10783e0,0x107fdf0,0xb661b0}) Call(f);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        Check(Word(0x18daa60)==0xff800000 && Word(0x18da878)==0x7f800000);
        for (U f:{0x10756c0,0x1075740,0x1075750,0x1075760,0x1075770,0x70bfb0,0x70c5f0,
                  0x70bfe0,0x70bf80,0xb661b0}) Call(f);
        type=bptest::Describe(0x1549fa4,0xa0);
        Check(Call(0x70b7e0)==type && Call(0x70c5b0)==type && Call(0x70c950)==0x1577d3c);
        U ops[26]{};
        for (U f:{0x70c5d0,0x70c650,0x70c660}) Call(f,{P(ops)});
        for (U i:{18u,20u,21u,23u}) Check(ops[i]==Word(type+4*i));
        U temp[0xa0/4]{},ref[2]{};
        Call(0x70c710,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Call(0x70c770,{},{P(temp)});
        Call(0x70b840,{0,0,0,0,P(temp)});
        Call(0x70ba60,{0,P(temp)});
        Call(0x70c6f0,{},{0});
    }
    static void Done() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x70bf00,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4 && !Word(0x18daa5c));
        for (U f:{0x10aa1f0,0x10aa190,0x10aa170,0x10aa660,0x10aa780,0x10aa720,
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
        Word(u+0x1ac)=P(sim);
        Word(u+0x82c)=P(actor);
        Call(0x4fb060,{},{e});
        unit32::SetupEntity(e);
        Word(e+0x194)=P(bp);
        Word(e+0x70)=Word(u+0x78)=mesh.mesh;
        Word(e+0x7c)=Bits(1);Word(e+0x80)=Bits(.5f);Word(e+0x84)=Bits(-1);
        Word(u+0xb0)=Bits(.25f);Word(u+0xb4)=Bits(1);Word(u+0xb8)=Bits(1.5f);
        Place(0);
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,u,Lookup(0x1541984));
        cmdlist32::Bind(a,reading,e,Lookup(0x1543018));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,reading,P(actor),Lookup(0x154a9e4));
    }
    U New() {
        U ref[2]{},other[2]{};
        Call(0x70c670,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        Check(Call(0x70c990,{},{P(ref)})==ref[0]);
        Call(0x70b820,{0,ref[0]+16},{P(other)});
        Check(ref[0]==other[0] && ref[1]==other[1]);
        return ref[0];
    }
    void Save(FILE* f) {
        Writer a(f);
        Bind(a,false);
        U x=New();
        Word(x+0x70)=P(actor);Word(x+0x74)=P(sim);
        Byte(x+0x78)=d.Flag(2);
        Call(0x65a020,{x+0x80,d.Flag(3)?u:0});
        Call(0x664000,{x+0x88,d.Flag(1)?e:0});
        Word(x+0x90)=d.k-2;
        auto p=d.Pivot(0);
        Call(0x70bb10,{P(&p),x});
        for (U j=0;j<4;++j) {
            U record[]{j,d.k*513u+j*0x8000u};
            Call(0x713c00,{x+0x50,0,P(record)});
        }
        if (d.k%3==0) a.Write(type,reinterpret_cast<void*>(x));
        else Call(d.k%3==1?0x70c810:0x70c980,{x,0,0,0,0,P(&a)});
        Call(0x70c6f0,{},{x});
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if (d.k%3==0) a.Read(type,reinterpret_cast<void*>(x));
        else Call(d.k%3==1?0x70c800:0x70c970,{P(&a),x});
        Check(Word(x+0x80)==(d.Flag(3)?u+4:0) && Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Word(x+0x88)==(d.Flag(1)?e+4:0));
        Emit(Word(x+0x90));Print(*reinterpret_cast<Data::Vector*>(x+0x94));
        Check(Word(x+0x54)-Word(x+0x50)==32);
        for (U j=0;j<4;++j) Emit(Word(Word(x+0x50)+8*j+4));
        Call(0x70cda0,{0,x+16},{1});
    }
    void Create() {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,"unit={AttachBoneToEntityBone=moho.entity_methods.AttachBoneToEntityBone} target={}");
        scripttask32::Attach(vm,u+8,"unit");
        scripttask32::Attach(vm,e,"target");
        blueprint32::Run(vm,d.Start());
        blueprint32::Run(vm,check);
        m=actor[5]-0x44;
        Check(m==actor[4]-0x44 && Word(m+0x80)==u+4 && Word(m+0x88)==e+4);
        Check(!Word(m+0x4c) && Word(m+0x54)-Word(m+0x50)==8);
        Emit(Word(Word(m+0x50)));Emit(Word(m+0x90));
        Emit(Call(0x75e760,{0,u+8}));Emit(Call(0x75e760,{0,e}));
        Trace();
    }
    void Place(U j) {
        auto p=d.Target(j);
        std::memcpy(reinterpret_cast<void*>(e+0x98),&p,28);
    }
    void Trace() {
        U b=pose32::Bone(pose.p,Word(Word(m+0x50)));
        Print(*reinterpret_cast<Data::Vector*>(m+0x94));Emit(Byte(b+0x60));Print(Word(pose.p+0x2c));
        Print(*reinterpret_cast<Data::Pose*>(Call(0x5f1450,{0,b})));
    }
    void Tick(U j) {
        Place(j);
        if (auto* action=Change(j)) blueprint32::Run(vm,action);
        if (j==4) {
            auto p=d.Pivot(j);Call(0x70bb10,{P(&p),m});
        }
        if (j==5) Call(0x70bb30,{0,0,0,0,0,m});
        if (j==6) Call(0x664000,{m+0x88,0});
        if (j==8) Call(0x664000,{m+0x88,e});
        Call(0x70bbe0,{0,m});
        Trace();
        Check(vm.Top()==0);
    }
    void Finish() {
        blueprint32::Run(vm,"moho.manipulator_methods.Destroy(m)");
        Check(actor[4]==P(actor)+16 && actor[4]==actor[5] && !Word(e+4));
        Call(0x70cdd0,{pose.p});
        Check(Word(pose.p+0x2c)==0xff800000);
        for (float value:{.5f,.125f,1.f,.5f})
            Call(0x70cdb0,{pose.p,0,0,0,0,0,0,Bits(value)});
        Check(Word(pose.p+0x2c)==Bits(1));
        U b=pose32::Bone(pose.p,1);
        Call(0x70cde0,{b});
        Check(Byte(b+0x60)&4);
        Call(0x4fb400,{},{e});
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace boneentity
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return boneentity::Cases<boneentity::Original>(argc,argv,"boneentity32.tmp");
}
