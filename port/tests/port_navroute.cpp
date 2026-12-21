#include "navroute_fixture.h"
#include "navadvance_driver.h"
#include "../src/moho/NavigationRoute.h"
#include "../src/moho/CommandGroups.h"

namespace navroute {
using namespace Moho;
SOCellPos ToCell(Cell v) { return {v.x,v.z}; }
U Code(SOCellPos p) { return Pack({p.x,p.z}); }
struct Route : NavigationRoute { void CheckBlockage(SOCellPos) override {} };
struct Native : navadvance::Native,NavigationGroupPlanner {
    std::shared_ptr<Route> routes[3];
    PathGrid costs,dirs;
    NavigationCostField field;
    bool reply;
    explicit Native(const Case& d):navadvance::Native(d),costs{width,height,{},d.cost},
        dirs{width,height,{},d.dirs},field{costs,d.packed},reply(d.request) {
        mAgentId=d.id;
        for (U k=0;k<3;++k) {
            auto& r=routes[k]=std::make_shared<Route>();
            auto& s=r->State();
            s.mType=PMT_Invalid;
            s.mFlags18=d.routeFlags;
            s.mRemainingTicks=d.renew;
            s.mPlanner=this;
            s.mAllowPriority=d.priority;
            s.mGoal={d.rx,d.rz};
            s.mGoalCell=k==2 ? ToCell(d.high):ToCell(d.low);
            s.mRequested=k==2 ? ToCell(d.low):ToCell(d.high);
            s.mMin=s.mMax=s.mGoalCell;
            s.mPreviousDirections=&dirs;s.mPreviousFlags=2;
            if (d.field) s.mField=&field;
            r->State().mActiveCosts=&costs;
            if (d.Directions(k)) r->State().mDirections=&dirs;
            if (k!=2 && d.add) s.mStarts[d.id]={ToCell(d.high),1234};
        }
        if (d.First()) mRoutes[0]=routes[0];
        if (d.Second()) mRoutes[1]=routes[1];
        mPositionFlags=d.position;mGoalCell=ToCell(d.targetCell);
        mSteering.mDistanceSquared=d.other?500:80;
        mSteering.mFlags74=d.old;
        mUnknown56=d.other?16:d.mask;
    }
    void Setup(const Case& d) {
        Put(BrakingSpeed(d.max,d.brake));
        auto owner=std::make_shared<Route>();
        std::weak_ptr<Route> weak=owner;
        owner.reset();
        Log(!owner);Log(weak.expired());
        SOCellPos p{};
        Log(NearestRouteCell(dirs,p,ToCell(d.cell)));Log(Code(p));
        auto& r=*routes[2];
        Log(AddRouteStart(r,d.id+3,ToCell(d.cell),d.other));
        Log(UpdateRouteStart(r,d.id+5,ToCell(d.low)));
        Log(UpdateRouteStart(r,d.id+5,ToCell(d.high)));
        Log(UpdateRouteStart(r,d.id+5,ToCell(d.high)));
    }
    std::shared_ptr<NavigationRoute> RequestRoute(EPathMoveType type,SOCellPos source,
                                                  SCoordsVec2 goal,float scale) override {
        Log(type);Log(Code(source));Put(goal.x);Put(goal.z);Put(scale);
        return reply ? routes[2]:nullptr;
    }
    void After(const Case& d) {
        Log(mSteering.mFlags74);Put(mSteering.mGoal.x);Put(mSteering.mGoal.z);Log(Code(mGoalCell));
        for (auto& route:mRoutes) {
            unsigned value=0;
            for (U k=0;k<3;++k) if (route==routes[k]) value=k+1;
            Log(value);
        }
        Log(field.flags);
        for (auto& route:routes) {
            auto& s=route->State();
            Log(s.mFlags18);Log(s.mUnknown1A);Log(s.mStarts.size());
            Log(Code(s.mMin));Log(Code(s.mMax));Log(Code(s.mStartMin));Log(Code(s.mStartMax));
            for (U key:{d.id,d.id+3,d.id+5}) {
                auto entry=s.mStarts.find(key);
                if (entry!=s.mStarts.end()) { Log(Code(entry->second.mCell));Log(entry->second.mCost); }
            }
        }
    }
};
} // namespace navroute
int main(int argc,char** argv) { return navroute::Run<navroute::Native>(argc,argv); }
