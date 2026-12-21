#include "ai_brain_lua.h"
#include "skirmopen_fixture.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/SkirmishSetupLua.h"
#include "../src/moho/Unit.h"

#include <windows.h>

namespace skirmopen {
using namespace aibrain64;
struct Native : Inputs,Host {
    EntityDB db;
    Vm game{*this};
    SkirmishSetupLuaBindings bindings{game.groups,&sim};
    Unit units[size];
    CPlatoon p[2];
    PathGrid amphibious{8,8,{0,0},water},ground{8,8,{0,0},land};
    PathGrids paths;

    Native() {
        sim.mEntities=&db;
        sim.mLua=game.L;
        sim.mArmies={&game.army};
        sim.mPathGrids=&paths;
        paths.regions={&amphibious,&ground};
        game.Describe("SourceAndDestPathableLand","moho.platoon_methods",true);
        game.Initialize(init);
        for (U j=0;j<size;++j) {
            Check(units[j].CScriptObject::Attach(Global(game.L,UnitVar(j).c_str())));
            units[j].mConstant.mEntity.value=j+1;
        }
        for (U j=0;j<2;++j) {
            auto& group=p[j];
            group.mArmy=&game.army;
            group.mSim=&sim;
            group.mUniqueName=j?"Away":"ArmyPool";
            game.army.mPlatoons.push_back(&group);
            Check(group.Attach(Global(game.L,j?"group":"pool")));
            group.AddSquad(SQUADCLASS_Unassigned,"None");
        }
        for (auto& unit:units) p[0].Assign(unit,SQUADCLASS_Unassigned);
        CPlatoon expired;
        Check(expired.Attach(Global(game.L,"expired")));
    }
    void Trial(U i) {
        Prepare(i);
        paths.regions[0]=i%11 ? &amphibious:nullptr;
        paths.regions[1]=i%13 ? &ground:nullptr;
        auto& values=game.army.mVariable.mValues17C;
        values[0]=handicap[0];
        values[1]=handicap[1];
        if (i%3) p[(i/size)&1].Assign(units[i%size],SQUADCLASS_Unassigned);
        Run(game.vm,"sample("+std::to_string(i)+")");
        handicap[0]=values[0];
        handicap[1]=values[1];
        Write(Result(game.vm));
    }
};
} // namespace skirmopen

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmopen::Cases<skirmopen::Native>(argc,argv);
}