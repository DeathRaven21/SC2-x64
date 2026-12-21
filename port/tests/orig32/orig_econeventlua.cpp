#include "script_task.h"
#include "unit_runtime.h"
#include "economy_events.h"
#include "blueprint.h"
#include "../econeventlua_fixture.h"

namespace econeventlua {
using bvser32::Word;
struct Army {
    U* vt;
    U raw[33]{};
    static U __thiscall Economy(Army* self) { return P(self->raw); }
    Army() {
        static U methods[10]{};
        methods[9]=P(reinterpret_cast<void*>(Economy));vt=methods;
        Check(Call(0x8a2f60,{P(raw)})==P(raw));
    }
    ~Army() { Call(0x8a31b0,{0,P(raw)}); }
};

// The compact runtime doesn't unwind local C++ objects on a Lua error.
// Keep the temporary live across the protected call and release it next time.
static U argument,wrapper;
static int __cdecl Probe(U) {
    Call(0x8a77f0,{P(&argument)});
    argument=Call(0xefe00e,{},{20});
    Call(0x46f450,{0,argument},{wrapper,1});
    Call(0x8a7ad0,{0,0,0,0,0,argument},{wrapper});
    return 0;
}

struct Original {
    script32::State vm;
    Army army;
    unit32::Unit unit;
    U sim[0xac0/4]{},u=unit.Obj(),head=u+0x878;
    Original() {
        Call(0x8a77e0,{P(&argument)});
        for (U f:{0x107fdf0,0x1080d60,0x1080d80,0x1080e40,0x1080e50,0x1080e60,
                  0x8a7bd0,0x8a7bf0,0x1080e70,0x1080e90}) Call(f);
        for (U p=Word(0x152933c);p;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(p+4)),
                        reinterpret_cast<char*>(Word(p+8)),reinterpret_cast<char*>(Word(p+12)));
        wrapper=P(vm.wrapper);
        U binding=Word(0x1528288);
        Call(bvser32::Slot(binding,0),{0,binding},{wrapper});
        Call(0x500e80,{0x1529338,0,0,0,0,wrapper});
        U fn[7]{0x133b3ac,P("probe"),P(""),P(""),0,P(reinterpret_cast<void*>(Probe)),0};
        Call(0x501450,{0,P(fn)},{wrapper});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Run(source);
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        scripttask32::Attach(vm,unit.Entity(),"unit");
        Word(u+0x1ac)=P(sim); Word(u+0x1b0)=P(&army); sim[0x8dc/4]=wrapper;
        Word(head)=Word(head+4)=head;
    }
    ~Original() {
        Call(0x8a77f0,{P(&argument)});
        Call(0x4fb400,{},{unit.Entity()});
    }
    void Run(const std::string& s) { blueprint32::Run(vm,s); }
    void Step(U kind) {
        for (U n=Word(head+4);n!=head;n=Word(n+4)) {
            U e=n-0x48,r=Word(e+0x60);
            if (r && kind) for (U k=0;k<3;++k) Word(r+20+4*k)=Word(r+8+4*k);
            Call(0x8a6e30,{},{e});
            for (U k:{0x54,0x58,0x78,0x7c}) Show(Word(e+k));
            Show(!!Word(e+0x60));
        }
    }
    void Clear() {
        Check(Word(head+4)==head && Word(head)==head && army.raw[31]==P(army.raw+31));
        Call(0x46f8c0,{},{vm.Get(),P("log")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace econeventlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    unit32::RegisterUnits(false,false);
    unit32::RegisterEconomyEvents();
    Call(0xb661b0);
    int rc=econeventlua::Run<econeventlua::Original>(argc,argv);
    unit32::FinishEconomyEvents();
    scripttask32::Finish();
    return rc;
}
