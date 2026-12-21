#include "entity_catch.h"
#include "weapon_script.h"
#include "blueprint.h"
#include "unit_runtime.h"
#include "../attackforms_fixture.h"

namespace attackforms {
using bvser32::Word;
struct Original {
    script32::State vm;
    unit32::Unit owner;
    unit32::Entity victim;
    void Apply() {
        Call(0x500e80,{0x1529338,0,0,0,0,P(vm.wrapper)});
        Check(vm.Top()<=1);
        if (vm.Top()) Call(0x426690,{},{vm.Get(),1});
    }
    void Run(const std::string& s) { blueprint32::Run(vm,s); }
    void Attach() {
        Call(0x4fb060,{},{owner.Entity()});unit32::SetupEntity(owner.Entity(),true);
        Call(0x4fb060,{},{victim.Obj()});unit32::SetupEntity(victim.Obj());
        scripttask32::Attach(vm,owner.Entity(),"owner");
        scripttask32::Attach(vm,victim.Obj(),"victim");
    }
    void Notify(bool live) {
        U arg=live ? victim.Obj():0;
        Call(0x69ce40,{},{owner.Entity(),0x1367890,P(&arg)});
        Check(!vm.Top() && !Word(owner.Entity()+4));
    }
    void Show() { std::puts(blueprint32::Result(vm).c_str()); }
    void Failure() {
        // The handler invokes what() and branches to the weak-link cleanup.
        // Keep the original exception and the host runtime separated.
        entitycatch32::CheckHandler(0x1451b48,0x69d044,0x69d00c,-24);
    }
    ~Original() {
        Call(0x4fb400,{},{victim.Obj()});
        Call(0x4fb400,{},{owner.Entity()});
    }
};
void Prepare() {
    weaponvm::Prepare();
    Check(Call(0x69db80)==0x1577d14);
    Call(0x106fdc0);
    Check(Word(0x1577d18)+1==Word(0x1577d20));
    Check(Word(Word(0x1577d14))==0x69a110 && Word(Word(0x1577d1c))==0x69de20);
    for (U f:{0x106fbf0,0x1077830,0x107fdf0}) Call(f);
}
} // namespace attackforms

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    attackforms::Prepare();
    int result=attackforms::Cases<attackforms::Original>(argc>1 ? std::atoi(argv[1]):512);
    weaponvm::Finish();
    return result;
}
