#include "navgroup_fixture.h"
#include "../src/moho/NavigationGroupRoute.h"
#include "../src/moho/PathSearch.h"

namespace navgroup {
using namespace Moho;
SOCellPos AsCell(Cell c) { return {c.x,c.z}; }
U Pack(SOCellPos c) { return pathsearch::Pack({c.x,c.z}); }
struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override {} };
struct Native : NavigationAgent {
    NavigationGroup group;
    std::shared_ptr<Route> route=std::make_shared<Route>();
    PathGrid costs;
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    explicit Native(const Case& d) : costs{width,height,AsCell(d.origin),d.cost} {
        auto& state=group.mState;
        group.mFlags=d.groupFlags;group.mPlacementFlags=d.placement;
        group.mLeader=d.leader ? this:nullptr;
        group.mLeaderCell=AsCell(d.a);
        group.mLeaderPosition={d.x+.75f,d.z-.5f};
        state.mHeading=d.heading;
        state.mFlags60=7;state.mUnknown6C=56;state.mUnknown78=0xce31;
        state.mSlotMin={-1,-2};state.mSlotMax={3,4};
        state.mSlots.resize(d.empty ? 1:2);
        if (!d.empty) {
            state.mOrder.push_back(1);
            auto& slot=state.mSlots[1];
            slot.mAgent=this;slot.mUnknown2C=d.brake;slot.mFlags35=7;slot.mUnknown34=2;
            group.mAgentCount=1;
        }
        mSteering.mFlags21=d.flags21;mFlags=d.flags54;mMotionFlags=5;
        mSteering.mMaxSpeed=d.max;mSteering.mTurnRate=d.rate;
        mUnknown6C=d.radius;mPosition={d.x,1,d.z};
        mCell=AsCell(d.p);mPreviousCell=AsCell(d.b);mGoalCell=AsCell(d.low);
        if (d.grid) mCosts=&costs;
        route->State().mGoalCell=AsCell(d.goalCell);
        route->State().mRequested=d.repeat ? AsCell(d.high):AsCell(d.goalCell);
        if (d.routeGrid) route->State().mDirections=&costs;
        if (d.show) route->State().mActiveCosts=&costs;
        if (d.route) mRoutes[0]=route;
    }
    void Slots(bool b) { SetGroupSlots(group,b); }
    void Reset() { ResetGroupRoute(group); }
    void Set(bool use) { Log(SetGroupRoute(group,use ? route:nullptr)); }
    void Activate() { ActivateGroupRoute(group); }
    void ActivateRoute() { ActivateGroupRoute(group,route); }
    void Clear() { ClearGroupRoute(group); }
    void Snapshot() {
        auto& s=group.mState;
        Log(group.mLeader==this);Log(group.mFlags);Log(group.mPlacementFlags);
        Log(s.mRoute.lock()==route);Log(s.mCosts==&costs);Log(mMotionFlags);
        Put(group.mLeaderPosition.x);Put(group.mLeaderPosition.z);
        Log(Pack(group.mLeaderCell));Log(Pack(s.mPreviousCell));Log(s.mLimit);
        Put(s.mHeading);Put(group.mHeading);Log(Pack(s.mGoalCell));
        Put(s.mUnknown40);Put(s.mUnknown48);Log(s.mUnknown4D);Log(s.mFlags60);
        Log(s.mUnknown6C);Log(Pack(s.mSlotMin));Log(Pack(s.mSlotMax));
        Log(s.mUnknown75);Log(s.mUnknown76);Log(s.mUnknown78);
        if (!s.mOrder.empty()) {
            auto& slot=s.mSlots[1];
            Put(slot.mUnknown2C);Log(slot.mUnknown34);Log(slot.mFlags35);
        }
    }
};
} // namespace navgroup
int main(int argc,char** argv) { return navgroup::Run<navgroup::Native>(argc,argv); }
