#include "attack_path_host.h"
#include "platoon_range_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/WeaponBlueprint.h"

namespace atRange {
using namespace aibrain64;
struct Driver : attackPath::Native {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>& group) override { mGroup=group; }
    } agents[N];
    std::shared_ptr<NavigationGroup> groups[N];
    CAiAttackerImpl attackers[N];
    UnitWeapon weapons[N];
    RWeaponBlueprint weaponType{"primary",&catalog};
    explicit Driver(Case t) : attackPath::Native(t.Map()) {
        rng.mTwister.Seed(t.Seed());
        weaponType.mTargetPathType=PMT_Count;
        weaponType.mIgnoreIfDisabled=t.Strict();
        units[N-1].mArmy=&game.enemy;
        units[N-1].mVariable.mLayer=ELayer(t.Layer());
        for (U j=0;j<t.Count();++j) {
            auto& u=units[j];
            u.mVariable.mTransform28.position=cmdr::Vec(t.Position(j));
            u.mVariable.mUnknown115=t.Dead(j);
            u.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.Map().Movement());
            u.mUnitVariable.mPathMove=EPathMoveType(t.Map().Path());
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed(j)?-1:0);
            u.mNavigationAgent=agents+j;
            if (t.Group(j)) {
                auto& group=groups[j];
                group=std::make_shared<NavigationGroup>();
                group->mUnknown58=t.Formation(j);
                agents[j].JoinGroup(group);
            }
            if (t.Weapon(j)) {
                auto& w=weapons[j];
                w.mBlueprint=&weaponType;
                w.mFlags7C=t.Mask(j);
                w.mEnabled=t.Enabled(j);
                w.mAttributes.mMaxRadius=t.Range(j);
                u.mAttacker=attackers+j;
                attackers[j].mUnit=&u;
                attackers[j].mPrimary=&w;
            }
            if (!j) platoon.mSquads[0]->mClass=ESquadClass(t.Squad(j));
            else platoon.Assign(u,ESquadClass(t.Squad(j)));
        }
    }
    ~Driver() {
        for (auto& unit:units) {
            unit.mAttacker=nullptr;
            unit.mNavigationAgent=nullptr;
        }
    }
    void Issue(int op,Case t) {
        CUnitCommandList result;
        auto point=cmdr::Vec(t.Goal());
        switch (op) {
        case 0: result=AttackPlatoonAtRange(platoon,units[N-1],t.Limit()); break;
        case 1: result=AttackPlatoon(platoon,point); break;
        case 2: result=MovePlatoonInRange(platoon,point,t.Limit()); break;
        }
        Value(rng.mTwister.mIndex);
        Value(result.size());
        for (auto& command:result) Value(command.Get()->mConstant.mId);
    }
};
} // namespace atRange
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return atRange::Cases<atRange::Driver>(argc>1?std::atoi(argv[1]):1152);
}
