#include "entity_spawn.h"
#include "unit_economy_lua.h"
#include "../unitrates_fixture.h"

namespace rates {
using bvser32::Word;
struct Army {
    U* vt;
    U raw[33]{},methods[10]{};
    static U __thiscall Economy(Army* self) { return P(self->raw); }
    Army():vt(methods) {
        methods[9]=P(reinterpret_cast<void*>(Economy));
        Check(Call(0x8a2f60,{P(raw)})==P(raw));
    }
    ~Army() { Call(0x8a31b0,{0,P(raw)}); }
};

struct Original {
    script32::State vm;
    unit32::Unit unit;
    Army army;
    U bp[0x940/4]{},u=unit.Obj(),b=P(bp);
    Original() {
        rates32::Register(vm,true);
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        Word(u+0x19c)=Word(u+0x690)=b;Word(u+0x1b0)=P(&army);
        // The synthetic unit has no constructor. Seed the unrelated default
        // capture rate and repair regeneration around the slots under test.
        Word(u+0x6fc)=Bits(1);Word(u+0x710)=Bits(10);
        Check(!vm.Run(setup));
        scripttask32::Attach(vm,unit.Entity(),"actor");
    }
    ~Original() {
        Call(0x7a2140,{u+0x81c,0});
        if (auto p=Word(u+0x824)) { Call(0x401eb0,{p});Call(0xbbc8a0,{},{p}); }
        Call(0x4fb400,{},{unit.Entity()});
    }
    void Step(const Sample& d) {
        Word(u+0x318)=d.flags[0];Word(u+0x31c)=d.flags[1];
        Word(b+0x540)=Bits(d.defaults[0]);Word(b+0x380)=Bits(d.defaults[1]);
        Word(b+0x37c)=Bits(d.defaults[2]);Word(b+0x52c)=Bits(d.defaults[3]);
        blueprint32::Run(vm,d.command.c_str());
        Print(Word(u+0x318));Print(Word(u+0x31c));
        for (U j=9;j<=23;++j) Print(Word(u+0x6c0+j*4));
        U request=Word(u+0x824);Check(request);
        for (U j=0;j<3;++j) {
            Print(Word(request+8+j*4));Word(request+20+j*4)=Bits(d.amount);
        }
        Call(0x79df40,{},{u});
        Print(Word(u+0x828));
        blueprint32::Run(vm,"trace()");
        for (U j=16;j<=19;++j) Print(Word(u+0x6c0+j*4));
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Top());
    }
};
} // namespace rates

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    reftest::Register();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    for (auto fn:{0x10671e0,0x1070280}) Call(fn);
    int rc=rates::Cases<rates::Original>(argc,argv);
    weaponvm::Finish();return rc;
}
