#include "ai_brain_lua.h"
#include "entity_spawn.h"
#include "../texturelua_fixture.h"

namespace texturelua {
using namespace aibrain32;
struct Original {
    script32::State vm;
    unit32::Entity actor;
    U mesh[0x70/4]{},lod[14]{},sets[4][13]{};
    U e=actor.Obj();
    Original() {
        Describe();
        Apply(vm);
        blueprint32::Run(vm,init);
        Call(0x4fb060,{},{e});
        unit32::SetupEntity(e);
        scripttask32::Attach(vm,e,"actor");
        Call(0x609c40,{e+0x108});
        Word(P(mesh)+0x64)=P(lod);
        Word(P(mesh)+0x68)=P(lod+14);
        lod[11]=P(sets);
        lod[12]=P(sets+4);
        for (U i=0;i<4;++i) spawn32::SetText(P(sets[i]+1),names[i]);
    }
    ~Original() {
        for (auto& set:sets) Call(0x4034a0,{0,P(set+1)});
        if (U s=Word(e+0x248)) {
            if (U entries=Word(s+8)) Call(0xbbc8a0,{},{entries});
            Call(0xbbc8a0,{},{s});
        }
        Call(0x612780,{0,0,0,0,e+0x108});
        Call(0x4fb400,{},{e});
    }
    void Step(U i) {
        Word(e+0x78)=i/20%3 ? P(mesh):0;
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf("%s %x ",Result(vm).c_str(),Word(e+0x180));
        if (U s=Word(e+0x248))
            for (U p=Word(s+8);p!=Word(s+12);p+=44) Trace(reinterpret_cast<void*>(p),41);
        Trace(reinterpret_cast<void*>(Word(e+0x108)),Word(e+0x10c)-Word(e+0x108));
    }
};
} // namespace texturelua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    Call(0x10783e0);
    aibrain32::Bind(0x10788d0,0x1078a00);
    return texturelua::Cases<texturelua::Original>(argc,argv);
}
