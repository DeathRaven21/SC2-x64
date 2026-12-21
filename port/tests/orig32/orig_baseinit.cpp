#include "child_probe.h"
#include "skirm_setup.h"
#include "unit_runtime.h"
#include "../baseinit_fixture.h"

namespace baseinit {
using namespace aibrain32;
struct Original : bases32::World {
    unit32::Unit troop;
    U m;
    static U __thiscall LookupBase(void*,const stats32::Text*) { return 0; }
    explicit Original(U i) {
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        Call(0x4fb060,{},{troop.Entity()});
        unit32::SetupEntity(troop.Entity(),true);
        scripttask32::Attach(vm,troop.Entity(),"troop");
        *reinterpret_cast<unsigned char*>(troop.Entity()+0x185)=1;
        sim.rules.vt[0x94/4]=P(reinterpret_cast<void*>(LookupBase));
        blueprint32::Run(vm,"configure("+std::to_string(i)+")");
        script32::ChildProbe(P(vm.wrapper),"childPosition()");
        m=Word(Base("INITIAL")+0x44);
    }
    ~Original() { Call(0x4fb400,{},{troop.Entity()}); }
    void Share(float x,U r) { Call(0x953eb0,{m},{Bits(x),r}); }
    void Fill(U r) { Call(0x954a70,{m},{r}); }
    void Show(U r) {
        for (U j=0;j<9;++j) Value(CallSSE(0x9548a0,{0,0,0,0,0,m},{j,r}));
    }
};
} // namespace baseinit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bases32::Register();
    unit32::RegisterUnits(false);
    for (std::uint32_t fn:{0x1083ea0,0x10845a0,0x106d330,0x1083f00,0x1083f20,0x1083f30,0x1083f40,0x1083f70}) Call(fn);
    aibrain32::Describe();
    return baseinit::Cases<baseinit::Original>(argc,argv);
}
