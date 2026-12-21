#include "damage_force.h"
#include "../damageactions_fixture.h"

namespace damageactions {
using bvser32::Word;
static U __thiscall Value(U p) { return p+4; }
struct Driver : force::World {
    U previous,armor[num][12]{},vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    Driver() {
        reftest::Register();
        unit32::RegisterUnits(false);
        SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
        for (U fn:{0x10671e0,0x1070280,0x107b260,0x107f8b0,0x107f8c0,0x107f8d0,
                   0x107f8e0,0x107f8f0,0x107f900,0x107f910,0x107f940,0x107fdf0,0xb661b0}) Call(fn);
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),sim});
        Word(0x18ca52c)=sim;Word(0x18dd01c+12)=0;
        Word(sim+0x9fc)=P(values);Word(sim+0xa00)=P(values)+4;
        Word(sim+0xae8)=Word(sim+0xaec)=sim+0xae8;
        for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        U methods[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(methods)});
        blueprint32::Set(vm.Get(),methods,"unit_methods");
        blueprint32::Release(methods);
        for (U j=0;j<num;++j) {
            U u=units[j].Obj();
            auto* head=armor[j];
            head[0]=head[1]=head[2]=P(head);head[11]=0x101;
            Word(u+0x870)=P(head);
            Word(u+0x1b0)=0;
            Word(u+0x724)=Bits(.75f);
        }
        unit32::Entity other;
        blueprint32::Run(vm,"expired={}");
        Call(0x4fb060,{},{other.Obj()});unit32::SetupEntity(other.Obj());
        scripttask32::Attach(vm,other.Obj(),"expired");
        Call(0x4fb400,{},{other.Obj()});
        blueprint32::Run(vm,install);
    }
    ~Driver() {
        Word(0x18ca52c)=0;
        Call(0xecd720,{},{vm.Get(),previous});
    }
    void Step(const Sample& t) {
        Begin(t);
        U stats[]{Bits(t.radius)},agent[0x100/4]{0,0,P(stats)};
        agent[0x98/4]=Bits(.25f);agent[0x9c/4]=Bits(-.5f);
        for (auto& unit:units) {
            Word(unit.Obj()+0x768)=0;
            Word(unit.Entity()+0x8c)=Bits(94);Word(unit.Entity()+0x90)=Bits(120);
        }
        if (t.agent) Word(units[t.victim].Obj()+0x768)=P(agent);
        blueprint32::Run(vm,t.command);
        Word(units[t.victim].Obj()+0x768)=0;
        for (auto& unit:units) Print(&Word(unit.Entity()+0x8c),1);
        Print(agent+0x98/4,2);Print(agent+0x2c/4,4);
        Check(!taskcounts32::Count(0x72b770));
        Trace();
    }
};
} // namespace damageactions
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=damageactions::Cases<damageactions::Driver>(argc,argv);
    weaponvm::Finish();
    return rc;
}