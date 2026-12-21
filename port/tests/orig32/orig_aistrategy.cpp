#include "ai_brain_lua.h"
#include "skirm_resource.h"
#include "unit_runtime.h"
#include "../aistrategy_fixture.h"

namespace strategy {
using namespace aibrain32;
struct Original {
    script32::State vm;
    Sim sim;
    Brain brain,other;
    skirmres::Original budget;
    Spec spec;
    unit32::Unit troop;
    U bp[0xcc/4]{},unitBP[0x60/4]{},manager[0xfc/4]{};

    static U __thiscall Parse(void* rules,category32::Category* cat,const char* key) {
        Check(!std::strcmp(key,"FACTORY"));
        cat->Init();
        cat->helper=P(rules);
        cat->Add(37);
        return P(cat);
    }
    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        other.Attach(vm,"other");
        Call(0x4fb060,{},{troop.Entity()});
        unit32::SetupEntity(troop.Entity(),true);
        scripttask32::Attach(vm,troop.Entity(),"troop");
        Word(troop.Obj()+0x19c)=P(unitBP);
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        brain.At(0xcc)=P(&sim);
        brain.At(0xd4)=P(manager);
        bp[1]=P(&spec);
        bp[0x5c/4]=42;
        manager[0x4c/4]=P(&brain);
        manager[0x50/4]=P(bp);
        manager[0x7c/4]=budget.m;
        manager[0xac/4]=2;
        manager[0xb4/4]=1;
    }
    ~Original() {
        brain.At(0xd4)=0;
        Call(0x4fb400,{},{troop.Entity()});
    }
    void Prepare(U i) {
        unitBP[0x5c/4]=37+(i&1);
        for (U r:{0,1}) Word(budget.Budget(r)+0x2c)=Bits(12.5f+r);
    }
    std::string Exercise(U i) {
        blueprint32::Run(vm,"exercise("+std::to_string(i)+")");
        return Result(vm);
    }
    void Dump(U i) {
        Check(spec.last==42);
        Value(spec.calls);
        for (U offset:{0xac,0xb0,0xb4,0xf8}) Value(manager[offset/4]);
        for (U r:{0,1}) {
            Value(Word(budget.Budget(r)+0x2c));
            budget.Show(i%8,r);
        }
    }
};
} // namespace strategy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (std::uint32_t fn:{0x106be30,0x1084240,0x10845a0}) Call(fn);
    Call(0x106d2c0);
    aibrain32::Bind(0x106d2e0,0x106d330);
    aibrain32::Bind(0x106d370,0x106d3a0);
    aibrain32::Describe();
    return strategy::Cases<strategy::Original>(argc,argv);
}
