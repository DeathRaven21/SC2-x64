#include "navplacement_fixture.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/CommandPath.h"

namespace navplacement {
using namespace Moho;
struct Route final : NavigationRoute {
    void CheckBlockage(SOCellPos) override {}
};
struct Native : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    std::shared_ptr<Route> primary=std::make_shared<Route>(),other=std::make_shared<Route>();
    PathGrid normal,alternate,region;
    explicit Native(const Trial& t) :
        normal{width,height,{},t.q.cost},alternate{width,height,{},t.alternate.cost},
        region{width,height,{},t.regions.cost} {
        mCosts=&normal;
        mRegions=t.region?&region:nullptr;
        primary->State().mActiveCosts=&alternate;
        primary->State().mDirections=t.active==1 ? &region:nullptr;
        other->State().mActiveCosts=&alternate;
        other->State().mDirections=t.active==2 || t.active==3 ? &region:nullptr;
        if (t.active && t.active!=3) mRoutes[0]=primary;
        if (t.active>=2) mRoutes[1]=other;
        if (t.group) mGroup=group;
        group->mLeader=t.group>1 ? this:nullptr;
        group->mPlacementFlags=t.group==3;
        group->mForwardDistance=t.distance;
        group->mHeading=t.angle;
        if (t.group==4) group->mLeaderCell={t.cell.x,t.cell.z};
        mPreviousCell={t.old.x,t.old.z};
        mPositionFlags=t.flags;
        mFlagsA0=t.skip;
        mFlagsA8=t.flags;
        mUnknownA9=5;
        mUnknownDC=99;
        mUnknown24=9;
    }
    void Run(const Trial& t) {
        auto r=ActiveRoute();
        Log(r==primary ? 1:r==other ? 2:0);
        SCoordsVec2 d{t.direction[0],t.direction[1]};
        Log(PathDirectionIndex(d));
        if (t.heading==0) SetFacing(d);
        if (t.heading==1) SetHeading(t.angle);
        if (t.heading==2) StoreDirection(d);
        if (t.heading==3) StoreHeading(t.angle);
        Put(mUnknown24);Put(mDirection.x);Put(mDirection.z);
        Put(mCurrentHeading);Put(mHeading);
        Put(mFacingX);Put(mFacingZ);Log(mUnknown56);
        if (t.which==0 || t.which==3) {
            StorePosition({t.x,t.y,t.z});
            if (t.which==3) mPositionFlags=t.flags;
            Log(RecheckCell(t.place));
        } else {
            if (t.which==2) StorePosition({t.x,t.y,t.z});
            SetPosition({t.x,t.y,t.z},t.keep);
        }
        Put(mPosition.x);Put(mPosition.z);Put(mPosition.y);
        Log(mPositionFlags);Log(Pack({mCell.x,mCell.z}));Log(Pack({mPreviousCell.x,mPreviousCell.z}));
        Put(mFacingX);Put(mFacingZ);Log(mUnknown56);
        Put(mCorrection.x);Put(mCorrection.z);Log(mFlagsA8);Log(mUnknownA9);Put(mUnknownDC);
        Put(group->mLeaderPosition.x);Put(group->mLeaderPosition.z);
        Log(Pack({group->mLeaderCell.x,group->mLeaderCell.z}));
        Put(group->mForwardPoint.x);Put(group->mForwardPoint.z);
    }
};
} // namespace navplacement
int main(int argc,char** argv) { return navplacement::Run<navplacement::Native>(argc,argv); }
