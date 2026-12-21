#include "../src/moho/AiNavigator.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "navdest_fixture.h"

namespace navdest {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
template<class T> struct Navigator : T {
    void AbortMove(bool) override { std::abort(); }
};
struct Native {
    Spec spec;
    RUnitBlueprint bp{"goal",&spec};
    Unit unit;
    Agent agent;
    std::shared_ptr<NavigationGroup> group;
    CUnitCommand command;
    Navigator<CAiNavigatorLand> land;
    Navigator<CAiNavigatorAir> air;
    CAiNavigatorImpl* nav;
    gpg::Rect2i area;
    explicit Native(const Data& d) {
        nav=&land;
        if (d.air) nav=&air;
        nav->mGoal={d.goal[0],d.goal[1],d.goal[2]};
        nav->mStatus=EAiNavigatorStatus(d.status);
        nav->mUnit=&unit;
        std::memcpy(&land.mGoalCell,&d.cell,4);
        air.mUnknown84=true;
        unit.mNavigationAgent=d.agent?&agent:nullptr;
        unit.mVariable.mTransform28.position={d.point[0],d.point[1],d.point[2]};
        unit.mConstant.mBlueprint=&bp;
        bp.mFootprint.mSizeX=2;bp.mFootprint.mSizeZ=5;
        bp.mAltFootprint.mSizeX=3;bp.mAltFootprint.mSizeZ=4;
        unit.mVariable.mUnknown117=d.alt;
        agent.mMotionFlags=std::uint8_t(d.flags);
        if (d.group) group=std::make_shared<NavigationGroup>();
        agent.mGroup=group;
        command.mTarget.mType=STITARGET_Position;
        command.mTarget.mPosition=nav->mGoal;
        std::memcpy(&area,d.area,16);
    }
    auto Goal() const { return nav->GoalPosition(); }
    auto Cell() const { return nav==&air ? air.GoalCell() : land.GoalCell(); }
    auto Point() const { return NavigationGoal(area,{}).PointFor(unit); }
    auto Target() const { return CommandGoalCell(command,unit); }
    void Move(bool on) { nav->SetMoving(on); }
    U Flags() const {
        return agent.mMotionFlags|(nav->IsMoving()<<8)|(nav->IsIdle()<<9)|(air.mUnknown84<<10);
    }
};
} // namespace navdest
int main(int argc,char** argv) {
    return navdest::Cases<navdest::Native>(argc,argv);
}
