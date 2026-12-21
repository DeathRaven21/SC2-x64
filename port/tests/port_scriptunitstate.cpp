#include "freshscript.h"
#include "scriptunitstate_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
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
    Verify(unit.HasAbilities());
    {
        Unit empty;
        Verify(!empty.HasAbilities());
        empty.DisableAllAbilities();
    }
    for (U i=0;i<2;++i) {
        auto& info=v.mAbilities[i];
        info.mActivated=d.order&1;
        info.mState=EAbilityStateType((d.order+i)%4);
    }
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
    unit.mVariable.mUnknown116=false;
    freshscript::Probe(sim.mLua,d.disable);
    // The x86 runner checks enum diagnostics separately in luadiag.
    freshscript::Probe(sim.mLua,R"lua(
for j,id in {'PuLse','missing'} do
    local ok,err=pcall(actor.IsUnitAbilityState,actor,id,'invalid')
    assert(not ok and string.find(err,'Invalid enum value invalid'))
end
)lua");
    Show(unit.mVariable.mUnknown116);
    for (auto& info:v.mAbilities) {
        Show(info.mEnabled);Show(info.mActivated);Show(info.mState);
    }
    freshscript::Probe(sim.mLua,d.add);
    Show(unit.mVariable.mUnknown116);
    for (auto& info:v.mAbilities) {
        std::printf("[%s:%s]",info.mBlueprint->mResourceId.mName.c_str(),info.mName.c_str());
        Show(info.mActivationTick);Show(info.mCooldownTick);Show(info.mEnabled);
    }
}
} // namespace scriptunitstate

int main(int argc,char** argv) {
    return freshscript::Cases<scriptunitstate::Trial,scriptunitstate::Bindings>(argc,argv,scriptunitstate::Play);
}
