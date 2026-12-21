#pragma once
#include "navformation_fixture.h"
#include "../src/moho/NavigationFormation.h"
#include "../src/moho/CommandPath.h"

namespace navformation {
using namespace Moho;
SOCellPos CellOf(Cell p) { return {p.x,p.z}; }
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override { std::abort(); } };
struct Native {
    Agent agents[maxMembers];
    std::shared_ptr<NavigationGroup> owner=std::make_shared<NavigationGroup>();
    NavigationGroup& g=*owner;
    NavigationGroupState& s=g.mState;
    std::shared_ptr<Route> route=std::make_shared<Route>();
    PathGrid grid;
    explicit Native(const Case& d) : grid{width,height,{},d.cells} {
        g.mFlags=d.flags;g.mPlacementFlags=d.placement;
        g.mAgentCount=d.count;g.mForwardDistance=-2;
        s.mSlots.resize(d.count+1);s.mUnknown4D=d.delay;s.mHeading=d.heading;
        s.mGoalCell=CellOf(d.goal);s.mUnknown40=d.reach;s.mUnknown76=d.count;
        s.mRoute=route;
        if (d.leader) g.mLeader=&agents[d.leader-1];
        for (U i=0;i<d.count;++i) {
            auto& a=agents[i];
            auto& b=d.agents[i];
            a.mGroup=owner;a.mAgentId=i+1;
            a.mPosition={b.x,0,b.z};a.mCell=CellOf(b.cell);a.mGoalCell=CellOf(b.goal);
            a.mFlags=b.flags&1;a.mMotionFlags=(b.flags>>1)&3;a.mFlagsA8=(b.flags>>3)&1;
            a.mUnknown28=b.mode;a.mUnknown6C=b.radius;a.mCurrentHeading=b.heading;
            a.mBucketId=b.flags&16?0xffff:3;
            auto& p=a.mSteering;
            p.mGroupIndex=i+1;p.mMaxSpeed=b.speed;p.mFlags4D=(b.flags>>5)&1;
            p.mFlags21=(b.flags>>6)&1;p.mBrake=(b.flags>>7)&1;
            p.mSpeed=2.5f;p.mFlags80=3;p.mVelocity={3,4};
            s.mOrder.push_back(i+1);
            auto& slot=s.mSlots[i+1];slot.mAgent=&a;slot.mGoal={b.gx,b.gz};
            slot.mFlags35=7;slot.mUnknown34=9;slot.mUnknown2C=3;
            slot.mUnknown14.x=b.offset;
        }
    }
    void Select(const Case& d) {
        s.mUnknown09=d.center;s.mUnknown68=d.heading;
        route->State().mDirections=&grid;
        route->State().mFlags18=d.routeFlags;route->State().mRemainingTicks=d.skip;
        route->State().mGoalCell={11,17};
        for (U i=0;i<d.count;++i) {
            auto flags=d.agents[i].flags;
            s.mSlots[i+1].mSize=1+(flags>>9)%7;
            if (flags&256) {
                agents[i].mRoutes[0]=route;
                route->State().mStarts[i+1]={agents[i].mCell,std::uint16_t((flags>>12)%4)};
            }
        }
        Out(SelectFormationLeader(g));
        Out(Bits(s.mUnknown64));Out(Bits(s.mUnknown68));Out(Bits(g.mHeading));
        Out(Pack({s.mGoalCell.x,s.mGoalCell.z}));Out(Pack({g.mLeaderCell.x,g.mLeaderCell.z}));
        Out(Bits(g.mUnknown58));Out(s.mUnknown54);
    }
    void Probe(const Case& d) {
        if (d.choose) return Select(d);
        Out(FormationMoving(g));Out(FormationSlot(g,g.mLeader));
        UpdateFormationSpeed(g);
        if (d.op==0) ReleaseFormationMembers(g);
        if (d.op==1) DeactivateFormation(g);
        else if (d.op==2) StopFormation(g,true);
        else Out(CheckFormationArrival(g));
    }
    void Report(const Case& d) {
        Out(g.mFlags);Out(g.mPlacementFlags);Out(Bits(g.mForwardDistance));
        Out(g.mLeader?g.mLeader->mAgentId:0);Out(s.mUnknown4D);Out(Bits(s.mUnknown40));
        Out(s.mUnknown76);Out(!s.mRoute.expired());Out(FormationMoving(g));
        for (U i=0;i<d.count;++i) {
            auto& a=agents[i];auto& slot=s.mSlots[i+1];
            Out(a.mMotionFlags);Out(a.mUnknown28);Out(Bits(a.mHeading));
            Out(Bits(a.mFacingX));Out(Bits(a.mFacingZ));Out(Bits(a.mSteering.mSpeed));
            Out(a.mSteering.mFlags80);Out(Bits(a.mSteering.mVelocity.x));
            Out(Bits(slot.mUnknown2C));Out(Bits(slot.mDistanceSquared));
            Out(slot.mUnknown34);Out(slot.mFlags35);
        }
    }
};
} // namespace navformation
