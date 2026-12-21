#include "navcontrol.h"
#include "navland_fixture.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/NavigationRoute.h"

namespace navland {
using namespace Moho;
U Pack(SOCellPos cell) { return std::uint16_t(cell.x)|(U(std::uint16_t(cell.z))<<16); }
struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override { std::abort(); } };
struct Driver : Native,NavigationGroupPlanner {
    PathGrid costs,regions,dirs;
    PathGrids manager;
    std::shared_ptr<Route> route=std::make_shared<Route>();
    bool reply;
    Driver(NativeEngine& e,const Data& d):Native(e,d),costs{dim,dim,{},d.costs},
        regions{dim,dim,{},d.regions},dirs{dim,dim,{},d.dirs},reply(d.response) {
        e.army.mVariable.mPersonality=d.Personality();
        manager.regions.assign(6,&regions);manager.costs.assign(6,&costs);
        e.sim.mPathGrids=&manager;e.sim.mGroupPlanner=this;e.sim.mWaterChecks=true;
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        unit.mUnitVariable.mPathMove=EPathMoveType(d.type);
        command.mVariable.mType=EUnitCommandType(d.command);
        land.mMovement=ERuleBPUnitMovementType(d.lastMovement);
        a.mAgentId=d.id;a.mCell={std::int16_t(d.agentCell),std::int16_t(d.agentCell>>16)};
        if (d.local) a.mBucketId=1;
        a.mTag=d.requestType;
        if (d.hasGrid) a.mRegions=&regions;
        if (d.first) a.mRoutes[0]=route;
        if (d.second) a.mRoutes[1]=route;
        a.mMotionFlags=d.alt;a.mSteering.mFlags21=d.mu;
        group->mState.mGoalCell=d.oldCell ? land.mGoalCell:SOCellPos{-1,-1};
        group->mType=d.requestType;
        if (d.groupRoute) group->mState.mRoute=route;
        auto& s=route->State();
        s.mType=EPathMoveType(d.requestType);s.mRegion=1;s.mFlags18=4|(d.apply?0x40:0);
        s.mRequested=s.mGoalCell={2,8};s.mGoal={2.25f,8.5f};
        if (d.hasGrid) s.mRegions=&regions;
        s.mCosts=route->State().mActiveCosts=&costs;
        s.mPreviousDirections=&dirs;s.mPreviousFlags=2;if (d.direct) route->State().mDirections=&dirs;
        if (d.first || d.second) s.mStarts[d.id]={a.mCell};
    }
    void ChangeAgentLayer(NavigationAgent&,unsigned i) override { Log(0xb41a00);Log(i); }
    std::shared_ptr<NavigationRoute> RequestRoute(EPathMoveType type,SOCellPos cell,SCoordsVec2 p,float amount) override {
        Log(0xb4dcd0);Log(type);Log(Pack(cell));Log(Bits(p.x));Log(Bits(p.z));Log(Bits(amount));
        return reply ? route:nullptr;
    }
    void Start(NativeEngine& e,const Data& d) {
        Log(e.army.IsHuman());Log(CurrentCommandType(unit));
        SCoordsVec2 xz{d.point.x,d.point.z};
        bool changed=false;
        Log(land.PrepareGoal(xz,d.force,changed));Log(changed);Raw(&xz,2);
    }
    void Issue(const Data& d) {
        switch(d.op) {
        case 0:case 1:case 2:Log(nav.SetGoalXZ({d.point.x,d.point.z},d.force));break;
        case 3:case 4:Log(nav.SetGoalXYZ(d.point,d.force));break;
        case 5:case 6:Log(nav.SetGoal(area,d.force));break;
        case 7:case 8:Log(nav.UpdateGoal(d.point));break;
        case 9:nav.Track(&target);break;
        case 10:nav.Track(nullptr);break;
        case 11:unit.mNavigationAgent=nullptr;break;
        default:break;
        }
    }
    void TickNavigator() { Log(land.Tick()); }
    void Show() {
        Snapshot();Log(Pack(land.mGoalCell));Log(land.mMovement);
        Log(Pack(a.mCell));Log(a.mFlagsA0);Log(a.mRoutes[0]==route);Log(a.mRoutes[1]==route);
        Log(group->mState.mRoute.lock()==route);Log(Pack(group->mState.mGoalCell));Log(route->State().mStarts.size());
        Log(Pack(route->State().mRequested));Log(Pack(route->State().mGoalCell));Log(route->State().mFlags18);
    }
};
} // namespace navland
int main(int argc,char** argv) { return navland::Run<navcontrol::NativeEngine,navland::Driver>(argc,argv); }
