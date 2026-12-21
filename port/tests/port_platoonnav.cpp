#include "ai_brain_lua.h"
#include "platoon_nav_fixture.h"
#include "../src/moho/PlatoonNavigation.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/Unit.h"

#include <windows.h>

namespace pnav {
using namespace Moho;
struct Navigator : CAiNavigatorImpl {
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void AbortMove(bool flag) override { Require(!flag);std::printf("N"); }
};
struct Attacker : IAiAttacker {
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetDesiredTarget(const SCommandTarget& t) override {
        Require(!t.mType && !t.mEntity.Get());
        std::printf("A");
    }
};
struct Native {
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    aibrain64::Army army{brain,&sim};
    Navigator navigator;
    Attacker attacker;
    CUnitCommandQueue queues[n];
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    Unit units[n];
    CPlatoon platoon;
    void Run(const Trial& t) {
        sim.mEntities=&db;platoon.mArmy=&army;platoon.mSim=&sim;
        auto& squad=platoon.AddSquad(SQUADCLASS_Support,"None");
        PathGrid grid{8,8,{0,0},t.grid};
        agent.mCell={std::int16_t(t.start),std::int16_t(t.start>>16)};
        agent.mRegions=t.regions?&grid:nullptr;
        for (U j=0;j<n;++j) {
            auto& u=units[j];
            u.mConstant.mEntity.value=101+j;
            u.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.moves[j]);
            u.mVariable.mUnknown115=(t.dead>>j)&1;
            u.mCommandQueue=queues+j;
            queues[j].ResetDirty();
            u.mAttacker=(t.attacks>>j)&1?&attacker:nullptr;
            u.mNavigator=(t.navs>>j)&1?&navigator:nullptr;
            if (j<t.size) platoon.Assign(u,SQUADCLASS_Support);
        }
        units[0].mUnknown9AF=t.flying;
        units[0].mNavigationAgent=t.agent?&agent:nullptr;
        auto layer=platoon.MovementLayer();
        Require(layer==platoon.mTextD8);
        std::printf("%s %d ",layer.c_str(),UnitCanPathTo(units[0],t.x,t.z));
        squad.Stop();
        for (auto& q:queues) std::printf("%d",q.Dirty());
    }
};
} // namespace pnav
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return pnav::Cases<pnav::Native>(argc>1?std::atoi(argv[1]):1024);
}
