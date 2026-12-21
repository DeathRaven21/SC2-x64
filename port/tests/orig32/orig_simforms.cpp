#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "rule_categories.h"
#include "../simforms_fixture.h"

namespace simforms {
using namespace aibrain32;
static U previousBinding;
struct Original {
    rulecategories::Fixture f;
    script32::State vm;
    unit32::Entity actor;
    U data[0xb30/4]{},s=P(data),e=actor.Obj(),previous=0;
    void Play(Case q) {
        if (!q.n) for (U p=Word(0x152933c);p!=previousBinding;p=Word(p+16))
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(p+4)),
                        reinterpret_cast<const char*>(Word(p+8)),reinterpret_cast<const char*>(Word(p+12)));
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),s});
        Word(s+0x8cc)=f.p;
        Call(0x500e80,{0x1528284,0,0,0,0,P(vm.wrapper)});
        if (vm.Top()) Call(0x426690,{},{vm.Get(),U(vm.Top())});
        Apply(vm);
        U methods[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d0c,P(methods)});
        blueprint32::Set(vm.Get(),methods,"methods");blueprint32::Release(methods);
        blueprint32::Run(vm,q.Script());
        Call(0x4fb060,{},{e});unit32::SetupEntity(e);
        scripttask32::Attach(vm,e,"actor");Word(e+0x1a4)=s;
        for (U i=0;i<3;++i) Word(e+0xa8+i*4)=q.Bits(i);
        blueprint32::Run(vm,q.Shake());
        std::printf("%s",Result(vm).c_str());
        U p=Word(s+0xa1c),end=Word(s+0xa20);
        Show((end-p)/28);
        for (U i=p;i<end;i+=4) Show(Word(i));
        if (p) Call(0xbbc8a0,{},{p});
        Call(0x4fb400,{},{e});
        Call(0xecd720,{},{vm.Get(),previous});
    }
};
} // namespace simforms
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();unit32::RegisterUnits(false);
    for (unsigned f:{0x5046e0,0x1066630,0x1066540,0x106b300,0x106b320,0x106b330,
                     0x106b340,0x106b360,0x106f500,0xb661b0}) Call(f);
    simforms::previousBinding=bvser32::Word(0x152933c);
    Call(0x1080150);Call(0x1078420);
    return simforms::Cases<simforms::Original>(argc,argv);
}
