#include "freshscript.h"
#include "scriptunitstate_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitStateLua.h"

namespace scriptunitstate {
using namespace Moho;
struct Bindings {
    UnitStateBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};
static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    auto& v=unit.mUnitVariable;
    Verify(v.mAbilities.size()==2);
    for (auto& info:v.mAbilities) info.mActivated=d.order&1;
    auto* nav=unit.mNavigationAgent;
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } stub;
    stub.mFlagsA0=0xa1u|((d.order&1u)<<2);
    for (NavigationAgent* agent:std::array<NavigationAgent*,2>{nullptr,&stub}) {
        unit.mNavigationAgent=agent;
        unit.mVariable.mUnknown116=false;
        freshscript::Probe(sim.mLua,d.flags);
        Show(v.mFlags68[5]);Show(unit.mVariable.mUnknown116);Show(stub.mFlagsA0);
    }
    unit.mNavigationAgent=nav;
    for (const auto* code:{&d.probe,&d.finish}) {
        unit.mVariable.mUnknown116=false;
        freshscript::Probe(sim.mLua,*code);
        Show(U(v.mUnknown20));Show(U(std::uint64_t(v.mUnknown20)>>32));
        Show(unit.mVariable.mUnknown116);
        for (auto& info:v.mAbilities) Show(info.mEnabled);
    }
}
} // namespace scriptunitstate

int main(int argc,char** argv) {
    return freshscript::Cases<scriptunitstate::Trial,scriptunitstate::Bindings>(argc,argv,scriptunitstate::Play);
}
