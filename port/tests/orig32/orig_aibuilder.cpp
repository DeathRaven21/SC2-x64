#include "anipose.h"
#include "script_task.h"
#include "command_list.h"
#include "unit_runtime.h"
#include "unit_command.h"
#include "../aibuilder_fixture.h"

namespace aibuilder {
using namespace bvser32;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Resource : scm32::Resource {
    Resource() { Check(Load("arm.scm")); }
    ~Resource() { Drop(); }
};
struct Army {
    U* vt;
    U data[0x208/4]{},methods[8]{},brain[0xf4/4]{};
    scripttask32::Stage stages[6];
    static U __thiscall GetSim(Army*) { Show(0xc1);return 0; }
    static U __thiscall GetBrain(Army* self) { Show(0xc2);return P(self->brain); }
    Army() : vt(methods) {
        methods[1]=P(reinterpret_cast<void*>(GetSim));methods[7]=P(reinterpret_cast<void*>(GetBrain));
        for (int i=0;i<6;++i) Word(P(brain)+0xdc+4*i)=P(stages+i);
    }
};
struct Rules {
    U* vt;
    U methods[51]{},category[8]{},bits{},flags=0;
    static U __thiscall Lookup(Rules* r,const char* name) {
        r->bits=(r->flags>>Category(name)&1)<<3;
        return P(r->category);
    }
    Rules() : vt(methods) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[2]=1;category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    const Data& d;
    script32::State vm;
    Resource mesh;
    pose32::Pose pose{mesh,1},aim{pose};
    Army army;
    Rules rules;
    unit32::Unit actor,other;
    alignas(8) U raw[0xb70/4]{},dbdata[0xcd0/4]{};
    U sim=P(raw),db=P(dbdata);
    U controller[6]{pose.p,0,aim.p,0,P(controller)+16,P(controller)+16};
    U blueprint[0x900/4]{},bp=P(blueprint);
    U storage[0x70/4]{},b=0,second=P(storage),u=actor.Obj(),v=other.Obj();
    cmdlist32::Command commands[7];

    static void Setup() {
        scripttask32::Setup();
        scm32::Prepare();
        for (U f:{0x1098040,0x1098090,0x1098220,0x10756e0,0x1075050,0x638f70,0x638f90,
                  0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(f);
    }
    explicit Original(const Data& data) : d(data) {
        Call(0x795830,{u});Word(u)=0x13759e4;
        Call(0x4fb060,{},{u+8});unit32::SetupEntity(u+8,true);
        Word(sim+0x8cc)=P(&rules);Word(sim+0x8dc)=P(vm.wrapper);
        Word(sim+0x9d0)=db;Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        Call(0xb7f3f0,{sim+0x58});
        Check(Call(0x7eb8f0,{},{db,sim})==db);
        U binding=Word(0x1528288);
        Call(Slot(binding,0),{0,binding},{P(vm.wrapper)});
        blueprint32::Run(vm,setup);scripttask32::Attach(vm,u+8,"unit");
        Word(u+0x82c)=P(controller);Word(u+0x198)=5;Word(v+0x198)=6;
        Word(u+0x19c)=Word(v+0x19c)=bp;
        Word(u+0x1ac)=Word(v+0x1ac)=sim;Word(u+0x1b0)=Word(v+0x1b0)=P(&army);
        Word(bp+0x5c)=35;rules.flags=d.flags;
        Byte(bp+0x695)=d.Rally();Word(bp+0x514)=Bits(d.x);Word(bp+0x518)=Bits(d.z);
        std::memcpy(reinterpret_cast<void*>(u+0xa0),d.q,16);
        std::memcpy(reinterpret_cast<void*>(u+0xb0),d.p,12);
        b=Call(0x659fc0,{},{u});Check(b && Word(b)==0x1364dcc);
        Word(u+0x85c)=b;Word(v+0x85c)=second;
        Check(Call(0x6582b0,{},{second})==second); Word(second+4)=v;
        Check(taskcounts32::Count(0x65b5e0)==1 && !taskcounts32::Count(0x65b6d0));
        U thread=Word(b+0x58)-8;
        Check(Word(thread+12)==P(army.stages+3) && Byte(Word(thread+16)+20));
        Check(!(Op(1)&255) && (Op(19)&255) && (Call(0x657770,{0,second})&255));
        Op(2,{d.Enabled()});Op(7,{0});Check(Op(8)==b+0x60);
        for (auto& cmd:commands) {
            auto p=P(&cmd);
            Word(p+0xf8)=Word(p+0xfc)=p+0xf8;
            Word(p+0x100)=Word(p+0x104)=Word(p+0x10c)=p+0x110;
            Word(p+0x108)=p+0x120;Byte(p+0x149)=1;
        }
    }
    U Op(U slot,std::initializer_list<U> args={}) const { return Call(Slot(b,slot),{0,b},args); }
    void Positions() {
        for (V pos:{V{},V{-0.f,0,0},V{d.p[0],d.p[1],d.p[2]}}) {
            Op(16,{Bits(pos.x),Bits(pos.y),Bits(pos.z)});
            V out{};Check(Op(17,{P(&out)})==P(&out));Print(out.x);Print(out.y);Print(out.z);
        }
        blueprint32::Run(vm,"count=unit.n");
        Call(0x46f8c0,{},{vm.Get(),P("count")});
        Show(std::atoi(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)}))));
        Call(0x426690,{},{vm.Get(),1});
        U p=2+(5<<16),q=1+(7<<16);
        Op(20,{P(&p),bp});Op(20,{P(&q),bp});Op(21,{P(&p)});Check(Word(b+0x20)==1);
        Op(22);Check(!Op(23,{P(&p)}) && !p);
        Show(Op(19)&255);Op(18,{0});Show(Op(19)&255);Op(18,{1});
    }
    void State() {
        U n=Op(12);
        Show(Op(6)&255);Show(Op(5)&255);Show(n);Show(Op(11,{0})&255);
        for (U i=0;i<n;++i) Show(Word(Op(13,{i})+0x40));
        Check(!Op(13,{n}));
        for (auto& cmd:commands) {
            U p=P(&cmd);
            Show(Op(11,{p})&255);Show(Byte(p+0x149));Show((Word(p+0x104)-Word(p+0x100))/4);
        }
    }
    void Commands() {
        U first=P(commands+6),link[]{first+4,0},queue[11]{};
        Word(first+0x98)=d.kind;queue[4]=P(link);queue[5]=P(link+2);
        Show(Op(9)&255);Word(u+0x75c)=P(queue);Show(Op(9)&255);Word(u+0x75c)=0;
        for (U i=0;i<6;++i) {
            U p=P(commands+i);
            Word(p+0x40)=0x22+i;Word(p+0x98)=i==1 || i==3 ? 2:24;
            if (i==2 || i==5) Word(p+0x128)=other.Entity()+4;
            Op(10,{p,i==2?0u:i==4?U(-2):~0u});
            Byte(p+0x149)=0;
        }
        Op(7,{0});Op(4);State();
        Op(7,{0});Op(14,{P(commands+1)});Op(10,{P(commands+5),~0u});State();
        Op(15);State();
    }
    void Rally() {
        Op(7,{0});Op(4);
        Show(Op(6)&255);Show(Op(12));
        U first=Op(13,{0});
        if (first) {
            Show(Byte(first+0x14a));Show(Word(first+0x98));Show(Word(first+0x9c));Show(Word(first+0xa0));
            Print(Word(first+0xa4));Print(Word(first+0xa8));Print(Word(first+0xac));
        }
        Call(0x658290,{0,second},{d.Bit(2)});
        if (d.Bit(3)) Word(u+0x77c)=v+4;
        Byte(v+0x18d)=d.Bit(4);
        U a=P(&army);
        Word(a+0x1f4)=d.Bit(6);
        Word(a+0x1ec)=Bits(3);Word(a+0x1f0)=Bits(5);
        Word(a+0x1fc)=Bits(-1);Word(a+0x200)=Bits(1);Word(a+0x1f8)=Bits(d.Bit(7)?5.f:4.99f);
        cmd32::Command order(18);auto* x=order.values;x[0]=0x4123;
        if (d.Bit(8)) { x[4]=2;x[6]=Bits(5);x[7]=Bits(17);x[8]=Bits(10); }
        U entries[]{u+8,v+8},group[]{0,0,P(entries),P(entries+2)};
        U c=Call(0x7ff410,{},{sim,P(group),P(x),d.Bit(5)});
        Show(c!=0);Show(Op(12));Show(Call(0x657da0,{0,second}));
        if (c) {
            Show(Byte(c+0x14a));
            for (U it=Word(c+0x100);it!=Word(c+0x104);it+=4) Show(Word(Word(it)+0x190));
        }
        Op(15);Call(0x657e00,{0,second});
        for (auto ptr:{c,first}) if (ptr) Call(0x7f3070,{0,ptr},{1});
        for (U it=Word(db+0xcc4);it!=Word(db+0xcc8);it+=4) Show(Word(it));
        Check(!Word(db+12));
    }
    void Arms() {
        Op(2,{1});
        for (int i=0;i<d.Arms();++i) {
            struct Spec { float pitch,yaw;reftest::Text names[3];bool automatic; } def;
            def.pitch=d.Pitch(i);def.yaw=d.Yaw(i);def.automatic=d.Auto(i);
            for (U axis=0;axis<3;++axis) {
                auto* name=d.Name(i,axis);def.names[axis].assign(name,std::strlen(name));
            }
            Op(24,{P(&def)});
        }
        U n=(Word(b+0x50)-Word(b+0x4c))/4,nt=(Word(b+0x40)-Word(b+0x3c))/4;
        Show(n);Show(nt);Show(Op(19)&255);
        Check(U(taskcounts32::Count(0x65b6d0))==nt);
        Op(25,{d.Bit(5)});
        for (U i=0;i<n;++i) {
            U a=Op(26,{i});Check(a==Word(Word(b+0x4c)+4*i));
            Show(Byte(a+0x78));Show(Word(a+0x4c));Show(Word(a+0x90));
            Print(Word(a+0xa0));Print(Word(a+0xac));
        }
        Check(!Op(26,{n}) && !Op(26,{~0u}));
        Word(u+0x1f4)=v+12;
        for (U flag:{0,0,1,1}) {
            Op(27,{flag});
            Call(0x65f5c0,{P(&army)});
            for (U it=Word(b+0x3c);it!=Word(b+0x40);it+=4) {
                U task=Word(it),thread=Word(task+12);
                Check(Word(task+0x1c)==u && Word(task+0x20)==b && !Byte(task+20));
                Show(Byte(thread+0x18));Show(Word(thread+0x14));Word(thread+0x14)=12;
            }
        }
    }
    void Finish() {
        Op(0,{1});Word(u+0x85c)=0;
        Check(!taskcounts32::Count(0x65b5e0) && !taskcounts32::Count(0x65b6d0));
        Check(controller[4]==P(controller)+16 && controller[4]==controller[5]);
        army.stages[3].Tick();Check(army.stages[3].data[0]==P(army.stages+3));
        Call(0x659ad0,{},{second});
        Call(0x795840,{0,u});Call(0x4fb400,{},{u+8});
        Call(0x7eb9a0,{},{db});
    }
};
} // namespace aibuilder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    int rc=aibuilder::Cases<aibuilder::Original>(argc,argv);
    scripttask32::Finish();
    return rc;
}
