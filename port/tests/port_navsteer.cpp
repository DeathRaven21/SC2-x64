#include "navsteer_fixture.h"
#include "../src/moho/NavigationSteer.h"
#include "../src/moho/NavigationObstacles.h"
#include "../src/moho/CommandPath.h"

namespace navsteer {
using namespace Moho;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override {} };
struct Native : Agent {
    Agent leader;
    PathGrid grid;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    std::shared_ptr<Route> route[2]{std::make_shared<Route>(),std::make_shared<Route>()};
    explicit Native(const Data& d) : grid{width,height,{d.origin.x,d.origin.z},d.cost} {
        mAgentId=d.id;
        for(U k=0;k<2;++k) {
            for(U j=0;j<1+d.id%10;++j)
                route[k]->State().mStarts[d.id+j+(k&&d.turn)]={{d.p.x,d.p.z},0xffff};
            mRoutes[k]=route[k];
        }
        auto& s=mSteering;
        s.mMaxSpeed=d.max;s.mBrake=d.brake;s.mTurnRate=d.rate;s.mTurnFirst=d.turn;
        mPosition={d.x,4.5f,d.z};mCell={d.p.x,d.p.z};mPreviousCell={d.a.x,d.a.z};
        mUnknown28=3;mDirection={.8f,-.6f};mCurrentHeading=d.heading;
        s.mSpeed=d.speed;s.mFlags21=d.flags21;mMotionFlags=d.flags40;
        mFlags=d.flags54;mFlagsA0=d.flagsA0;s.mUnknown55=8;s.mFlags80=7;
        s.mGoal={d.goal[0],d.goal[1]};mUnknown6C=d.radius;
        s.mVelocity={3.f,-1.25f};s.mUnknownE8={86.f,2.f};
        mCosts=d.grid?&grid:nullptr;
        if (d.hasGroup) mGroup=group;
        s.mGroupIndex=1;
        group->mLeader=d.leader?&leader:nullptr;leader.mFlags=1;
        group->mFlags=d.groupFlags;group->mPlacementFlags=d.placement;
        group->mState.mHeading=-d.heading;
        group->mState.mSlots.resize(2);
        group->mState.mSlots[1]={this,{d.x,d.z},B(d.useSlot)};
    }
    void Snapshot() {
        auto& s=mSteering;
        Put(mPosition.x);Put(mPosition.z);Log(Pack({mCell.x,mCell.z}));
        Log(Pack({mPreviousCell.x,mPreviousCell.z}));Log(mUnknown28);
        Put(mDirection.x);Put(mDirection.z);Put(mCurrentHeading);Put(mHeading);Put(s.mSpeed);
        Put(mUnknown50);Put(mFacingX);Put(mFacingZ);Put(s.mGoal.x);Put(s.mGoal.z);
        Log(Pack({mGoalCell.x,mGoalCell.z}));Put(mUnknown6C);Put(s.mDistanceSquared);
        Put(s.mVelocity.x);Put(s.mVelocity.z);Put(mUnknownDC);Put(s.mUnknownE8.x);Put(s.mUnknownE8.z);
        Log(mPositionFlags);Log(s.mFlags4D);Log(s.mUnknown55);Log(mUnknown56);Log(s.mFlags80);
        for(U k=0;k<2;++k) {Log(bool(mRoutes[k]));Log(route[k]->State().mStarts.size());}
    }
    void Displace(const Data& d,U mask) {
        for (U k=0;k<2;++k) if (!(mask&(1u<<k))) mRoutes[k].reset();
        auto center=Point((d.low.x+d.high.x)/2,(d.low.z+d.high.z)/2);
        DisplaceNavigationAgent(*this,{center.x,center.z},{d.low.x,d.low.z},{d.high.x,d.high.z});
        Snapshot();
        Put(mPosition.y);
        for (auto& r:route) Log(r->State().mFlags18);
    }
    void Limit(const Data& d) {
        SCoordsVec2 v{d.x,d.z};Log(LimitSteeringSpeed(v,d.radius));Put(v.x);Put(v.z);
    }
    void SetGoal(const Data& d) { SetSteeringGoal(*this,{d.goal[0],d.goal[1]});Snapshot(); }
    void Finish() { FinishNavigationAgent(*this);Snapshot(); }
    void CheckDistance() { CheckGoalDistance(*this);Snapshot(); }
    void Stop(bool success,bool abort) { StopNavigationAgent(*this,success,abort);Snapshot(); }
};
} // namespace navsteer
int main(int argc,char** argv) { return navsteer::Run<navsteer::Native>(argc,argv); }
