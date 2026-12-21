#include "platoon.h"
#include "../skirmopen_fixture.h"

namespace skirmopen {
using namespace platoon32;
struct Original : Inputs {
    script32::State vm;
    World world;
    unit32::Unit units[size];
    Platoon p[2];
    U army=P(world.army);
    struct Grid {
        std::uint16_t w=8,h=8;
        U pad=0,origin=0;
        const std::uint8_t* values;
    } amphibious{8,8,0,0,water},ground{8,8,0,0,land};
    U a=P(&amphibious),b=P(&ground),ptrs[2]{P(&a),P(&b)};
    U paths[5]{0,P(ptrs),P(ptrs+2),P(ptrs+2),P(ptrs+2)},address=P(paths);

    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        Word(0x18ca52c)=Word(Word(vm.Get())+0x22c)=P(&world.sim);
        world.sim.data[0x8dc/4]=P(vm.wrapper);
        world.sim.data[0x92c/4]=P(&address);
        world.sim.data[0x938/4]=P(&army);
        world.sim.data[0x93c/4]=P(&army)+4;
        for (U j=0;j<size;++j) {
            U e=units[j].Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,UnitVar(j).c_str());
            Word(e+0x190)=j+1;
        }
        for (U j=0;j<2;++j) {
            p[j].Init(world,j?"Away":"ArmyPool","","");
            p[j].Attach(vm,j?"group":"pool");
            p[j].Add(0,"None");
        }
        for (auto& unit:units) Call(0x8421d0,{},{p[0].Obj(),unit.Obj()});
        U expired[13]{};
        Call(0x4fb060,{},{P(expired)});
        scripttask32::Attach(vm,P(expired),"expired");
        Call(0x4fb400,{},{P(expired)});
    }
    ~Original() {
        Word(0x18ca52c)=Word(Word(vm.Get())+0x22c)=0;
        for (auto& unit:units) Call(0x4fb400,{},{unit.Entity()});
    }
    void Trial(U i) {
        Prepare(i);
        ptrs[0]=i%11 ? P(&a):0;
        b=i%13 ? P(&ground):0;
        std::memcpy(world.army+0x204/4,handicap,sizeof(handicap));
        if (i%3) Call(0x8421d0,{},{p[(i/size)&1].Obj(),units[i%size].Obj()});
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        std::memcpy(handicap,world.army+0x204/4,sizeof(handicap));
        Write(Result(vm));
    }
};
} // namespace skirmopen

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    platoon32::Register();
    for (unsigned f:{0x107eb90,0x107ed80,0x107ee90,0x107dd60,0x1080080,0x1080090}) Call(f);
    aibrain32::Describe();
    return skirmopen::Cases<skirmopen::Original>(argc,argv);
}