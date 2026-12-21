#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../attachlua_fixture.h"

namespace attachlua {
using namespace aibrain32;
struct Original {
    script32::State vm;
    unit32::Unit actor;
    unit32::Entity base,lamp;
    U objects[3]{base.Obj(),actor.Entity(),lamp.Obj()};
    U lists[3][4]{},threads[3][8]{};
    U bp[0x940/4]{0x135aef0},army[0x308/4]{0x137c9bc},map[8]{0,0,0,0,16,16};
    U sim[0xb70/4]{},queue[12]{},motion[0x1f0/4]{actor.Obj()};
    Original() {
        sim[0x8d0/4]=P(map);
        sim[0x8dc/4]=P(vm.wrapper);
        Word(actor.Obj()+0x19c)=P(bp);
        Word(actor.Obj()+0x1ac)=P(sim);
        Word(actor.Obj()+0x1b0)=P(army);
        Word(actor.Obj()+0x75c)=P(queue);
        Word(actor.Obj()+0x154)=16;
        Word(actor.Obj()+0xa0)=Bits(1.f);
        motion[0x7c/4]=motion[0x80/4]=1;
        Describe();
        Apply(vm);
        blueprint32::Run(vm,init);
        for (U i=0;i<3;++i) {
            U e=objects[i];
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,i==1);
            scripttask32::Attach(vm,e,names[i]);
            Word(e+0x40)=P(threads[i]);
            Word(e+0x1e0)=Word(e+0x1e4)=P(lists[i]);
            Word(e+0x1e8)=P(lists[i]+4);
            Word(e+0x1f4)=Word(e+0x1f8)=~0u;
            Word(e+0x1fc)=Bits(1.f);
        }
    }
    ~Original() {
        for (U e:objects) {
            if (Word(e+0x1ec)) Call(0x75f1f0,{0,e},{Word(e+0x1ec)-4,0,0});
            Call(0x4fb400,{},{e});
        }
    }
    void Step(U i) {
        if (!(i%4)) {
            Word(actor.Obj()+0x868)=Bits(3.5f);
            Word(actor.Obj()+0x758)=(i/4)%5 ? P(motion):0;
            motion[0x90/4]=0;
        }
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf("%s ",Result(vm).c_str());
        Emit(Word(actor.Obj()+0x868));
        Emit(motion[0x78/4]);Emit(motion[0x90/4]&255);
        for (U e:objects) {
            Emit((Word(e+0x1e4)-Word(e+0x1e0))/4);
            for (U a=e+0x1f4;a<e+0x218;a+=4) Emit(Word(a));
        }
    }
};
} // namespace attachlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    Call(0x10783e0);
    aibrain32::Bind(0x1078520,0x1078580);
    return attachlua::Cases<attachlua::Original>(argc,argv);
}