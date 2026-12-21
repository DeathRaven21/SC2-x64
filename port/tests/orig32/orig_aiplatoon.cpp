#include "platoon.h"
#include "../aiplatoon_fixture.h"

namespace aiplatoon {
using namespace platoon32;
struct Original {
    script32::State vm;
    World world;
    Brain self;
    unit32::Unit units[size];
    Platoon p[count];

    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(world.army);
        self.At(0xcc)=P(&world.sim);
        world.army[0x26c/4]=P(&self);
        world.sim.data[0x8dc/4]=P(vm.wrapper);
        for (U j=0;j<size;++j) {
            auto e=units[j].Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,UnitVar(j).c_str());
            Word(e+0x190)=Id(j);
        }
        for (U j=0;j<count;++j) {
            p[j].Init(world,Name(j),Behavior(j),Pattern(j));
            p[j].Attach(vm,Var(j).c_str());
            U ref[]{p[j].Obj(),Lookup(0x154199c)};
            Check(Call(0x650000,{},{P(ref)})==p[j].Obj());
        }
        p[0].Add(0,"None");
        for (auto& unit:units) Call(0x8421d0,{},{p[0].Obj(),unit.Obj()});
        U expired[13]{};
        Call(0x4fb060,{},{P(expired)});
        scripttask32::Attach(vm,P(expired),"expired");
        Call(0x4fb400,{},{P(expired)});
    }
    ~Original() {
        for (auto& unit:units) Call(0x4fb400,{},{unit.Entity()});
    }
    void Trial(U i) {
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::printf("%s ",Result(vm).c_str());
        Print(world.LinkCount());
        for (auto& unit:units) {
            U target=Word(unit.Obj()+0x888);
            Print(target ? 1+(target-P(p))/sizeof(Platoon):0);
        }
        for (auto& group:p)
            for (U a=group.At(0x38);a<group.At(0x3c);a+=4) {
                U s=Word(a);
                std::printf("%x:%s.",Word(s+0x28),Text(s+0x2c));
                for (U b=Word(s+8);b<Word(s+12);b+=4) Print(Word(Word(b)+0x190));
            }
        std::puts("");
    }
};
} // namespace aiplatoon

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    platoon32::Register();
    Call(0x107eb90);
    aibrain32::Bind(0x106d140,0x106d1d0);
    aibrain32::Describe();
    return aiplatoon::Run<aiplatoon::Original>(argc,argv);
}
