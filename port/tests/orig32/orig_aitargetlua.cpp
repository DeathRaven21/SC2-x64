#include "weapon_script.h"
#include "unit_runtime.h"
#include "blueprint.h"
#include "../aitargetlua_fixture.h"

namespace targetlua {
using namespace bvser32;
struct Original {
    script32::State vm;
    unit32::Entity actor;
    U e=actor.Obj(),w=P(vm.wrapper);
    Original() {
        auto form=Word(0x1528288);
        Check(form==0x18d847c && Word(form+20)==0x6a18c0);
        Binding(reinterpret_cast<char*>(Word(form+4)),reinterpret_cast<char*>(Word(form+8)),
                reinterpret_cast<char*>(Word(form+12)));
        Call(0x500e80,{0x1528284,0,0,0,0,w});
        Call(0x426690,{},{vm.Get(),U(vm.Top())});
        blueprint32::Run(vm,setup);
        Call(0x4fb060,{},{e});
        unit32::SetupEntity(e);
        scripttask32::Attach(vm,e,"actor");
        Word(e+0xa8)=floats::Bits(-3.5f);
        Word(e+0xac)=floats::Bits(2);
        Word(e+0xb0)=floats::Bits(8.125f);
    }
    ~Original() {
        Check(!Word(e+4));
        Call(0x4fb400,{},{e});
    }
    void Step(const std::string& script) {
        blueprint32::Run(vm,script);
        U input[5]{},value[8]{},output[5]{};
        Call(0x46f8c0,{},{vm.Get(),P("input")});
        Call(0x46f450,{0,P(input)},{w,U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Check(Call(0x6a1730,{0,P(input)},{P(value)})==P(value));
        blueprint32::Release(input);
        Check(Call(0x6a15f0,{},{P(output),w,P(value)})==P(output));
        blueprint32::Set(vm.Get(),output,"output");
        blueprint32::Release(output);
        blueprint32::Run(vm,"result=result..'>'..display(output)");
        Show(blueprint32::Result(vm),value,value[1]==e+4);
        Call(0x67f390,{0,P(value+1)});
        Check(!Word(e+4) && !vm.Top());
    }
};

static void Prepare() {
    weaponvm::Prepare();
    unit32::RegisterUnits(false);
    for (U f:{0x1066540,0x1066630,0x106fe10}) Call(f);
    // Check the standalone enum serializer before the startup instance.
    Check(Call(0x6a1c50)==0x18d83f0);
    Check(Word(0x18d83fc)==0x6a1d10 && Word(0x18d8400)==0x6a1d30);
    Call(0x10a7690);
    for (U f:{0x106fe30,0x106fe70,0x106fe90,0x106fed0,0xb661b0}) Call(f);
}
} // namespace targetlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    targetlua::Prepare();
    int rc=targetlua::Run<targetlua::Original>(argc>1 ? std::atoi(argv[1]) : 512);
    weaponvm::Finish();
    return rc;
}
