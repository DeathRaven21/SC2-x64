#include "navrequest_fixture.h"
#include "../src/moho/NavigationRoute.h"

namespace navrequest {
using namespace Moho;
SOCellPos ToCell(Cell v) { return {v.x,v.z}; }
U Code(SOCellPos p) { return Pack({p.x,p.z}); }
struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override {} };
struct Native : NavigationAgent {
    PathGrid costs,regions,local,dirs;
    std::shared_ptr<Route> route=std::make_shared<Route>();
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    SOCellPos start;
    explicit Native(const Case& d):costs{width,height,ToCell(d.origin),d.cost},
        regions{width,height,ToCell(d.origin),d.regions},local{9,9,ToCell(d.origin),d.cost},
        dirs{width,height,ToCell(d.origin),d.directions},start(ToCell(d.b)) {
        mAgentId=d.id;
        mGoalCell=mCell=ToCell(d.p);mSteering.mFlags21=d.flags21;mMotionFlags=d.flags40;
        mSteering.mFlags4D=7;mSteering.mFlags74=11;
        if (d.first) mRoutes[0]=route;
        if (d.second) mRoutes[1]=route;
        if (d.hasGroup) mGroup=group;
        group->mFlags=d.groupFlags;
        if (d.groupRoute) group->mState.mRoute=route;
        auto& s=route->State();
        s.mType=EPathMoveType(2);s.mRegion=d.region;
        s.mRequested=s.mGoalCell=mCell;s.mGoal={d.x,d.z};
        s.mFlags18=d.routeFlags;s.mRemainingTicks=d.renew;s.mReuseRadius=7;
        s.mCosts=&costs;route->State().mActiveCosts=d.shortGrid?&local:&costs;
        if (d.useRegions) s.mRegions=&regions;
        s.mPreviousDirections=&dirs;s.mPreviousFlags=2;
        if (d.direct) route->State().mDirections=&dirs;
        if (d.preload) {
            s.mStarts[d.id]={ToCell(d.high)};
            s.mStarts[d.id+1]={ToCell(d.low)};
            s.mStarts[d.id-7]={ToCell(d.a)};
        }
    }
    void JoinGroup(const std::weak_ptr<NavigationGroup>& g) override { mGroup=g; }
    void Init(const Case& d) {
        auto x=group->mState.mRoute.lock();
        Log(x==route);x.reset();Log(!x);
        Log(SetRouteGoal(*route,{d.target[0],d.target[1]},start,d.adjust));Log(Code(start));
    }
    void Reuse(const Case& d) { Log(TryReuseRoute(*this,EPathMoveType(d.type),{d.goal[0],d.goal[1]})); }
    void Recheck(const Case& d) {
        Log(RetargetRoute(*route,{d.goal[0],d.goal[1]},start));Log(Code(start));
        Log(RecheckRouteGoal(*route));
    }
    void Apply(const Case& d) {
        Log(CanUseRoute(*route,ToCell(d.a)));Log(ApplyRoute(*this,route));
    }
    void Delay(const Case& d) {
        auto& s=route->State();
        if (d.far) {
            if (!s.mStarts.empty()) s.mMax={1850,320};
            else s.mGoalCell={850,160};
        }
        SetRouteDelay(*route,d.extra);Log(s.mExtent);Log(s.mEstimate);
    }
    void Snapshot(const Case& d) {
        Log(Code(mCell));Log(mUnknown28);Log(mSteering.mFlags4D);
        Put(mSteering.mGoal.x);Put(mSteering.mGoal.z);Log(Code(mGoalCell));
        Put(mSteering.mDistanceSquared);Log(mSteering.mFlags74);Log(mRoutes[0]==route);Log(mRoutes[1]==route);
        Log(group->mState.mRoute.lock()==route);Log(group->mFlags);
        auto& s=route->State();
        Log(s.mRegion);Log(s.mFlags18);Log(s.mDelayTicks);Log(s.mRemainingTicks);Log(s.mReuseRadius);
        Log(route->State().mActiveCosts==&costs);Log(s.mStarts.size());
        Log(Code(s.mRequested));Log(Code(s.mGoalCell));Put(s.mGoal.x);Put(s.mGoal.z);
        for (auto p:{s.mMin,s.mMax,s.mStartMin,s.mStartMax}) Log(Code(p));
        for (U id:{d.id,d.id+1,d.id+2}) Log(Code(RouteStart(*route,id)));
    }
};
} // namespace navrequest
int main(int argc,char** argv) { return navrequest::Run<navrequest::Native>(argc,argv); }
