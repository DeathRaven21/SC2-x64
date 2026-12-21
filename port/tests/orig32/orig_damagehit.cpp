#include "entity_spawn.h"
#include "blueprint.h"
#include "../damagehit_fixture.h"

namespace damagehit {
using namespace spawn32;
struct Army {
    U methods[22]{},vt=P(methods),pad=0,index=0,data[8]{},p=P(data);
    static U __thiscall Stats(U* self) { return P(self+3); }
    Army() {
        methods[21]=P(reinterpret_cast<void*>(Stats));
        Call(0x811880,{0,0,0,0,p});
        Call(0x811920,{0,0,0,0,p+0x14});
    }
    ~Army() {
        Call(0x811950,{p+0x14});
        Call(0x63da00,{0,data[1]},{1});
    }
    void Print() {
        for (U i=0;i<4;++i) {
            U item=Call(0x64f9a0,{},{p,P(paths[i]),0});
            U value=0;
            if (item && i<2) value=U(reinterpret_cast<stats32::Node*>(item)->mValue);
            if (item && i>=2) {
                U head=Word(item+0xac);
                if (Word(head)!=head) value=Word(Word(head)+16);
            }
            floats::Print(value);
        }
    }
};
struct Original {
    script32::State vm;
    Army armies[2];
    U simulation[0x900/4]{},sim=P(simulation);
    unit32::Unit units[2];
    unit32::Entity other;
    U shot[0x3d8/4]{},root[2][12]{},node[2][12]{};
    U entities[5]{units[0].Entity(),units[1].Entity(),other.Obj(),P(shot),0};
    Original() {
        Call(0x1066630);
        Word(sim+0x8dc)=P(vm.wrapper);
        blueprint32::Run(vm,setup);
        for (U i=0;i<4;++i) {
            U e=entities[i];
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,i<2);
            if (i==3) Word(e)=0x13747f4;
            scripttask32::Attach(vm,e,names[i]);
            Word(e+0x190)=0x610050+i;
        }
        for (U i=0;i<2;++i) {
            armies[i].index=4+i;
            auto* head=root[i];auto* entry=node[i];
            Word(units[i].Obj()+0x870)=P(head);
            head[0]=head[1]=head[2]=P(entry);head[11]=0x101;
            entry[0]=entry[1]=entry[2]=P(head);
            SetText(P(entry+3),"Armor");
        }
    }
    ~Original() {
        for (U i=0;i<4;++i) Call(0x4fb400,{},{entities[i]});
    }
    void Step(const Sample& s) {
        U data[0x8c/4]{},d=P(data),source=entities[s.source],target=entities[s.target];
        for (U i=0;i<4;++i) Word(entities[i]+0x1a8)=(s.flags>>i)&1?P(&armies[i&1].vt):0;
        node[1][10]=Bits(s.scale);
        Word(P(shot)+0x368)=s.launcher==3 ? 0:entities[s.launcher]+4;
        blueprint32::Run(vm,s.script);
        Call(0x664000,{d+0x38,source});
        Call(0x664000,{d+0x40,target});
        Word(d+0x5c)=Bits(s.amount);Word(d+0x7c)=U(s.self)<<16;
        SetText(d+0x60,s.type);
        Word(d+0x80)=Bits(1.25f);Word(d+0x84)=Bits(-2);Word(d+0x88)=Bits(3);
        floats::Print(CallSSE(0x79caf0,{0,0,0,0,0,units[1].Obj()},{d+0x60}));
        floats::Print(CallSSE(0x867d90,{},{target,d+0x38,d+0x5c,d+0x60}));
        floats::Print(Call(0x8647b0,{},{sim,d}));
        for (auto& army:armies) army.Print();
        std::puts(blueprint32::Result(vm).c_str());
        Call(0x664000,{d+0x38,0});
        Call(0x664000,{d+0x40,0});
        Call(0x4034a0,{0,d+0x60});
        Check(!vm.Top());
    }
};
} // namespace damagehit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=damagehit::Cases<damagehit::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
