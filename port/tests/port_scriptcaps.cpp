#include "freshscript.h"
#include "scriptcaps_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitCapabilityLua.h"
#include <cstring>

namespace scriptcaps {
using namespace Moho;

struct Bindings {
    UnitCapabilityBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};

static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    for (auto* code:d.steps) {
        unit.mVariable.mUnknown116=false;
        freshscript::Probe(sim.mLua,code);
        Show(U(unit.GetAttributes().mCommandCaps));
        Show(U(unit.GetAttributes().mToggleCaps));
        Show(unit.mVariable.mUnknown116);
    }
    unit.mUnitVariable.mUnknown1C=int(d.order*0x9e3779b9u);
    for (auto* code:d.controls) {
        unit.mVariable.mUnknown116=false;
        freshscript::Probe(sim.mLua,code);
        Show(U(unit.mUnitVariable.mUnknown1C));Show(U(unit.GetAttributes().mFireState));
        Show(unit.mUnitVariable.mFlags68[0]);Show(unit.mVariable.mUnknown116);
    }
    auto* agent=unit.mNavigationAgent;
    Verify(agent);
    unit.mVariable.mUnknown116=false;
    auto sample=[&](const char* code) {
        freshscript::Probe(sim.mLua,code);
        for (float value:{agent->mCorrection.x,agent->mCorrection.z}) {
            U bits;
            std::memcpy(&bits,&value,sizeof bits);
            Show(bits);
        }
        Show(unit.mVariable.mUnknown116);
    };
    sample(d.push);
    sample(d.shift);
    unit.mNavigationAgent=nullptr;
    sample(d.shift);
    unit.mNavigationAgent=agent;
}
} // namespace scriptcaps

int main(int argc,char** argv) {
    return freshscript::Cases<scriptcaps::Trial,scriptcaps::Bindings>(argc,argv,scriptcaps::Play);
}
