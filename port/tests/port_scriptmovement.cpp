#include "freshscript.h"
#include "scriptmovement_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitMovementLua.h"
#include "../src/moho/UnitMotion.h"

namespace scriptmovement {
using namespace Moho;

struct Bindings {
    UnitMovementBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};

struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};

static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    auto* saved=unit.mNavigationAgent;
    Agent agent;
    auto& steering=agent.mSteering;
    steering.mUnknown08=d.maxSpeed;
    steering.mUnknown1C=d.maxTurn;
    auto group=std::make_shared<NavigationGroup>();
    group->mFlags=0xa3;
    if (d.mode==2) agent.mGroup=std::make_shared<NavigationGroup>(); // expired
    if (d.mode==3) agent.mGroup=group;
    unit.mNavigationAgent=d.mode?&agent:nullptr;
    for (const auto* code:{&d.turn,&d.speed,&d.finish}) {
        unit.mVariable.mUnknown116=false;
        freshscript::Probe(sim.mLua,*code);
        for (unsigned i=2;i<=8;++i) Show(FloatBits(unit.GetAttributes().mValues[i]));
        Show(unit.mVariable.mUnknown116);
        for (float value:{steering.mUnknown0C,steering.mMaxSpeed,steering.mUnknown20,steering.mTurnRate})
            Show(FloatBits(value));
        Show(group->mFlags);
    }
    unit.mNavigationAgent=saved;
    freshscript::Probe(sim.mLua,d.live);
    unit.UpdateSpeed();
    Show(FloatBits(unit.mGuardState->goalMargin));
    auto* m=unit.mUnitMotion;
    Verify(m!=nullptr);
    if (!d.mode) unit.mUnitMotion=nullptr;
    freshscript::Probe(sim.mLua,d.recoil);
    unit.mUnitMotion=m;
    auto dump=[&] {
        for (auto v:{m->mRollVelocity,m->mVelocity,m->mPreviousVelocity,m->mBallisticImpulse})
            for (auto f:{v.x,v.y,v.z}) Show(FloatBits(f));
        Show(FloatBits(m->mGravityOverride));Show(U(m->mState));Show(U(unit.mVariable.mLayer));
    };
    dump();
    freshscript::Probe(sim.mLua,d.ballistic);
    dump();
}
} // namespace scriptmovement

int main(int argc,char** argv) {
    return freshscript::Cases<scriptmovement::Trial,scriptmovement::Bindings>(argc,argv,scriptmovement::Play);
}
