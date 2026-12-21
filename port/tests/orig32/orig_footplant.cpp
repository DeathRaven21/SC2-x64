#include "anipose.h"
#include "command_list.h"
#include "script_task.h"
#include "unit_runtime.h"
#include "../footplant_fixture.h"

namespace footplant {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Resource : scm32::Resource {
    Resource() { Check(Load("foot.scm")); }
    ~Resource() { Drop(); }
};
struct Original {
    static inline U type=0;
    Data d;
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1};
    unit32::Unit unit,platform;
    U bp[0x800/4]{},motion[0x130/4]{};
    std::array<float,25> flat=d.Platforms();
    std::uint16_t heights[25]{};
    U field[3]{P(heights),5,5},map[0x1578/4]{P(field)};
    U sim[0xb70/4]{0x1381b24},actor[6]{pose.p,0,0,0,P(actor)+16,P(actor)+16};
    U m=0,u=unit.Obj();

    static void Setup() {
        scripttask32::Setup();
        scm32::Prepare();
        pose32::RegisterTypes();
        unit32::RegisterUnits(false,false,true);
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x106bc40,0x10755c0,0x1075660,0x1075680,0x1075780,0x1075700,0x107fdd0,
                  0x1075210,0x1075220,0x1075280,0x10752e0,0x1075340,0x10753a0,0x1075400,
                  0x1075460,0x1075480,0x10754a0,0x10754c0,0x1075500,0x1075510,0x1075530,0x107fdf0,0xb661b0}) Call(f);
        for (U f=Word(0x152933c);f;f=Word(f+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(f+4)),
                reinterpret_cast<const char*>(Word(f+8)),reinterpret_cast<const char*>(Word(f+12)));
        for (U i=0;i<6;++i) Print(*reinterpret_cast<Data::Rotation*>(0x18dad68+i*16));
        for (U f:{0x10756c0,0x1075740,0x1075750,0x1075760,0x1075770,0x710650,0x7117f0,
                  0x710680,0x710620,0xb661b0}) Call(f);
        type=bptest::Describe(0x154a5b4,0xb0);
        Check(Call(0x710430)==type && Call(0x7117b0)==type && Call(0x711b40)==0x1577d4c);
        U ops[26]{};
        for (U f:{0x7117d0,0x711850,0x711860}) Call(f,{P(ops)});
        for (U i:{18u,20u,21u,23u}) Check(ops[i]==Word(type+4*i));
        U temp[0xb0/4]{},ref[2]{};
        Call(0x711910,{},{P(ref),P(temp)});
        Check(ref[0]==P(temp) && ref[1]==type);
        Call(0x711970,{},{P(temp)});
        Call(0x7106b0,{0,0,0,0,P(temp)});
        Call(0x7109d0,{0,P(temp)});
        Call(0x7118f0,{},{0});
    }
    static void Done() {
        bptest::ReleaseType(type);
        U temp[26]{};
        Call(0xb5cb00,{0,P(temp)});
        temp[0]=Word(type);
        Call(0x7105a0,{0,0,0,0,P(temp)});
        Check(temp[0]==0x131f4a4 && !Word(0x18dad64));
        for (U f:{0x10aa430,0x10aa400,0x10aa3a0,0x10aa380,0x10aa660,0x10aa780,0x10aa720,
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
        d.Fill(heights);
        Word(P(bp)+0x7d8)=P(flat.data());
        Word(P(bp)+0x7dc)=P(flat.data()+flat.size());
        Word(platform.Obj()+0x19c)=P(bp);
        Word(platform.Obj()+0xb0)=Bits(.5f);
        Word(platform.Obj()+0xb4)=Bits(7);
        Word(platform.Obj()+0xb8)=Bits(.25f);
        if (d.Flag(5)) Word(u+0x758)=P(motion);
        if (d.Flag(6)) Word(P(motion)+0x120)=platform.Obj()+4;
        Check(Call(0x710310,{P(motion)})==(d.Flag(6)?platform.Obj():0));
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,u,Lookup(0x1541984));
        cmdlist32::Bind(a,reading,P(sim),Lookup(0x153feb4));
        cmdlist32::Bind(a,reading,P(actor),Lookup(0x154a9e4));
    }
    U New() {
        U ref[2]{},other[2]{};
        Call(0x711870,{},{P(ref)});
        Check(ref[0] && ref[1]==type);
        Call(0x710470,{0,ref[0]+16},{P(other)});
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
        Word(x+0x88)=2;Word(x+0x8c)=1;Word(x+0x90)=d.k;
        Word(x+0x94)=d.Flag(1)?~0u:3;
        Byte(x+0x98)=d.Flag(1);
        Word(x+0x9c)=Bits(-.5f);Word(x+0xa0)=Bits(d.k*.25f);
        Byte(x+0xa4)=d.Flag(0);
        Word(x+0xa8)=Bits(30);Word(x+0xac)=Bits(.25f);
        for (U j=0;j<4;++j) {
            U record[]{j,d.k*513u+j*0x8000u};
            Call(0x713c00,{x+0x50,0,P(record)});
        }
        if (d.k%3==0) a.Write(type,reinterpret_cast<void*>(x));
        else Call(d.k%3==1?0x711ae0:0x711b70,{x,0,0,0,0,P(&a)});
        Call(0x7118f0,{},{x});
    }
    void Load(FILE* f) {
        Reader a(f);
        Bind(a,true);
        U x=New();
        if (d.k%3==0) a.Read(type,reinterpret_cast<void*>(x));
        else Call(d.k%3==1?0x711ad0:0x711b60,{P(&a),x});
        Check(Word(x+0x80)==(d.Flag(3)?u+4:0) && Word(x+0x70)==P(actor) && Word(x+0x74)==P(sim));
        Check(Byte(x+0x98)==d.Flag(1) && Byte(x+0xa4)==d.Flag(0));
        Fields(x);
        Check(Word(x+0x54)-Word(x+0x50)==32);
        for (U j=0;j<4;++j) Emit(Word(Word(x+0x50)+8*j+4));
        Call(0x711f90,{0,x+16},{1});
    }
    void Create() {
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
        blueprint32::Run(vm,"unit={}");
        scripttask32::Attach(vm,u+8,"unit");
        blueprint32::Run(vm,reject);
        blueprint32::Run(vm,d.Start());
        blueprint32::Run(vm,check);
        m=actor[5]-0x44;
        Check(m==actor[4]-0x44 && Word(m+0x80)==u+4 && !Word(m+0x4c) && Word(m+0x54)-Word(m+0x50)==24);
        Fields(m);
        for (U i=0;i<3;++i) Emit(Word(Word(m+0x50)+i*8));
    }
    void Fields(U x) {
        for (U off=0x88;off<0x98;off+=4) Emit(Word(x+off));
        Emit(Byte(x+0x98));Print(Word(x+0x9c));Print(Word(x+0xa0));
        Emit(Byte(x+0xa4));Print(Word(x+0xa8));Print(Word(x+0xac));
    }
    void Tick(U j) {
        Byte(u+0x18d)=j==11;
        Byte(platform.Obj()+0x18d)=j==10;
        auto q=d.Q(j);auto p=d.Sample(j);
        Data::Rotation inv{};
        Data::Point local{},normal{};
        Data::Pose t{q,{.25f,1,-.375f}};
        Call(0x711980,{P(&inv),P(&q)});
        Print(inv);
        Call(0x710270,{P(&t),P(&p),0,0,0,P(&local)});
        Print(local);
        Call(0x710400,{P(map),P(&normal)},{Bits(p.x),Bits(p.z)});
        Print(normal);
        Print(CallSSE(0x7016c0,{platform.Obj()},{P(&p)}));
        Print(CallF(0x711a30,{},{Bits(j*.0625f)}));
        for (U i=0;i<4;++i) {
            U b=pose32::Bone(pose.p,i);
            auto v=d.Local(j,i);
            std::memcpy(reinterpret_cast<void*>(b+28),&v,28);
            std::memcpy(reinterpret_cast<void*>(b+56),&v,28);
            Byte(b+0x60)=9;
        }
        Call(0x710a10,{0,m});
        for (U i=0;i<4;++i) {
            U b=pose32::Bone(pose.p,i);
            Emit(Byte(b+0x60));
            Print(*reinterpret_cast<Data::Rotation*>(b+28));
            Print(*reinterpret_cast<Data::Rotation*>(b+56));
            Print(*reinterpret_cast<Data::Pose*>(Call(0x5f1450,{0,b})));
        }
        Check(vm.Top()==0);
        std::puts("");
    }
    void Finish() {
        blueprint32::Run(vm,"moho.manipulator_methods.Destroy(m)");
        Check(actor[4]==P(actor)+16 && actor[4]==actor[5]);
        Check(!Word(u+4) && !Word(0x18dae64));
        auto q=d.Degenerate(1);
        for (U i=0;i<2;++i) {
            U b=pose32::Bone(pose.p,i);
            auto v=d.Local(0,i);
            v.q=d.Degenerate(i+2);
            std::memcpy(reinterpret_cast<void*>(b+28),&v,28);
            std::memcpy(reinterpret_cast<void*>(b+56),&v,28);
            Byte(b+0x60)=9;
            Call(0x5f1020,{P(&q),0,0,0,0,b});
            Print(*reinterpret_cast<Data::Rotation*>(b+28));
            Print(*reinterpret_cast<Data::Rotation*>(b+56));
            Print(*reinterpret_cast<Data::Pose*>(Call(0x5f1450,{0,b})));
        }
        Call(0x4fb400,{},{u+8});
    }
};
} // namespace footplant
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return footplant::Cases<footplant::Original>(argc,argv,"footplant32.tmp");
}
