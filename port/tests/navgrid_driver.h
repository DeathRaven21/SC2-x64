#pragma once
#include "navgrid_fixture.h"
#include "navformation_driver.h"
#include "../src/moho/NavigationLayout.h"
#include "../src/moho/NavigationGoal.h"

namespace navformation {
struct GridNative : Native {
    PathGrid cost;
    explicit GridNative(const GridCase& d) : Native(d),cost{width,height,{},d.costs} {
        s.mCosts=&cost;s.mGoalCell=CellOf(d.finish);
        s.mUnknown48=d.marks%690;s.mLimit=d.limit;
        s.mUnknown68=d.offset;s.mUnknown78=d.initial;
        s.mFlags60=d.marks&3;
        g.mLeaderPosition={d.start.x+.25f,d.start.z+.75f};g.mLeaderCell=CellOf(d.start);
        g.mForwardPoint={d.start.x+d.ahead,d.start.z-d.ahead};
        g.mForwardDistance=d.speed;
        route->State().mDirections=(d.routing&1)?&grid:nullptr;
        route->State().mActiveCosts=&cost;route->State().mGoalCell=CellOf(d.finish);
        for (U i=0;i<d.count;++i) {
            auto& slot=s.mSlots[i+1];auto& a=agents[i];auto flags=d.agents[i].flags;
            slot.mSlotId=i+1;slot.mSize=1+(flags>>9)%6;
            slot.mFlags35=(flags>>12)&7;slot.mUnknown34=flags%4==1?d.initial:0;
            a.mRadius=slot.mSize*.5f;a.mCosts=(flags&256)?&cost:nullptr;
            a.mSteering.mDistanceSquared=flags%500;
            if (flags&512) a.mRoutes[0]=route;
            a.mDirection={d.agents[i].offset,1};
        }
        BuildFormationRows(g);
        s.mUnknown5C=d.extent*d.extent;
        if (d.marks&4) g.mFlags&=~4u;
    }
    void Step(const GridCase& d,U j) {
        if (j==5 && (d.routing&4)) g.mPlacementFlags|=1;
        UpdateFormationSlots(g);
    }
    void Snapshot(const GridCase& d) {
        Out(g.mFlags);Out(s.mUnknown75);Out(s.mUnknown76);Out(s.mUnknown78);Out(Bits(s.mUnknown68));
        for (U i=0;i<d.count;++i) {
            auto& t=s.mSlots[i+1];
            Out(t.mAgent->mAgentId);Out(agents[i].mSteering.mGroupIndex);Out(t.mFlags35);
            Out(t.mUnknown34);Out(Bits(t.mUnknown2C));Out(Bits(t.mDistanceSquared));
            Out(Bits(t.mGoal.x));Out(Bits(t.mGoal.z));Out(Bits(t.mPrevious.x));Out(Bits(t.mPrevious.z));
        }
    }
};
} // namespace navformation
