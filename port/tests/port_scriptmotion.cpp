#include "freshscript.h"
#include "scriptmotion_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/UnitNavigationLua.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitNavigation.h"

namespace scriptmotion {
using namespace Moho;

struct Bindings {
    UnitNavigationBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};

static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    auto state=[&](const char* code) {
        unit.mVariable.mUnknown116=false;
        if (code) freshscript::Probe(sim.mLua,code);
        freshscript::Probe(sim.mLua,d.sample);
        Show(U(unit.mUnitVariable.mMovement));
        Show(U(unit.mUnitVariable.mPathMove));
        Show(U(unit.mVariable.mLayer));
        Show(unit.mVariable.mUnknown116);
        Show(unit.mLifecycle->mFootprintMarked);
        Show(unit.mLifecycle->mObstacleInstalled);
        Show(bool(unit.mUnitMotion));
        Show(bool(unit.mNavigator));
        auto* a=unit.mNavigationAgent;
        Show(bool(a));
        if (a) {
            Show(a->mTag);
            Show(bool(AgentCosts(*a)));
            Show(bool(AgentRegions(*a)));
        }
    };
    if (auto* motion=unit.mUnitMotion) motion->mVelocity={-3.25f,2.5f,float(d.order)/16};
    state(nullptr);
    state(d.occupy);
    state(d.clear);
    state(d.select.c_str());
    state(d.activate);
    state(sea);
    state(emerge);
    state(land);
    state(air);
    state(d.activate);
}
} // namespace scriptmotion

int main(int argc,char** argv) {
    return freshscript::Cases<scriptmotion::Trial,scriptmotion::Bindings>(argc,argv,scriptmotion::Play);
}
