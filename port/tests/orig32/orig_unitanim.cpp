#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "animmap_world.h"
#include "animfsm_world.h"
#include "anim.h"
#include "../unitanim_fixture.h"

namespace unitanim {
using namespace aibrain32;
struct Original {
    script32::State vm;
    animmap::Original map;
    animfsm::Original fsm;
    unit32::Unit actor;
    U sim[0x8d0/4]{};
    explicit Original(U i) : map(i),fsm(i) {
        sim[0x8cc/4]=P(&map.rules);
        Word(Word(vm.Get())+0x22c)=P(sim);
        Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"unit_methods");
        blueprint32::Release(table);
        Play(init);
        Call(0x4fb060,{},{actor.Entity()});
        unit32::SetupEntity(actor.Entity(),true);
        scripttask32::Attach(vm,actor.Entity(),"actor");
        Word(actor.Obj()+0x830)=i%9 ? P(fsm.tree):0;
        Word(actor.Obj()+0x83c)=i%11 ? map.m:0;
    }
    ~Original() { Call(0x4fb400,{},{actor.Entity()}); }
    void Play(const std::string& text) { blueprint32::Run(vm,text); }
};
} // namespace unitanim

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    for (std::uint32_t fn:{0x1075af0,0x1075b10,0x1075b70,0x1075bc0,0x1075c10,0x1075c40,
                          0x107b2b0,0x107b2c0,0x107b2d0,0x107b2e0,0x107b2f0,0xb661b0}) Call(fn);
    aibrain32::Describe();
    anim32::Enum(bvser32::Lookup(0x154b224),0x71c3c0);
    return unitanim::Cases<unitanim::Original>(argc,argv);
}
