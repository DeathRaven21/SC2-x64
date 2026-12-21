#include "flightnav_fixture.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/FlightNavigation.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/Sim.h"
#include "../src/moho/STIMap.h"
#include <algorithm>

namespace flightnav {
using namespace Moho;
struct Native {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>& group) override { mGroup=group; }
    } agent;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    HeightMap heights{dim-1,dim-1};
    STIMap map{heights};
    PathGrid region{},cost{};
    PathGrids grids;
    Sim sim;
    Native() {
        group->mState.mSlots.resize(3);
        grids.regions.push_back(&region);grids.costs.push_back(&cost);
        sim.mPathGrids=&grids;sim.mMap=&map;
    }
    void Test(Data& t) {
        agent.mPosition={t.pos.x,0,t.pos.z};
        agent.mMotionFlags=t.manual;
        agent.mFacingX=t.face.x;agent.mFacingZ=t.face.z;
        agent.mSteering.mGoal={t.goal.x,t.goal.z};
        agent.mSteering.mFlags4D=t.autoFacing;agent.mSteering.mGroupIndex=2;
        agent.JoinGroup(t.grouped?group:nullptr);
        group->mFlags=t.formation;group->mPlacementFlags=t.placement;
        auto& slot=group->mState.mSlots[2];
        slot.mPrevious={t.previous.x,t.previous.z};slot.mGoal={t.slot.x,t.slot.z};
        slot.mFlags35=t.active;
        SCoordsVec2 goal{1,2},facing{3,4};
        Show(FlightGoal(agent,goal,facing));
        Print(Pair{goal.x,goal.z});Print(Pair{facing.x,facing.z});
        Print(Pair{agent.mFacingX,agent.mFacingZ});

        std::copy_n(t.heights,area,heights.Data());
        region={dim,dim,{},t.region};cost={dim,dim,{},t.cost};
        map.SetWater(t.water,t.level);sim.mWaterChecks=t.check;
        auto cell=TruncatedCell(t.site);
        Show(FindDryCell(sim,cell));Show(U(cell.x));Show(U(cell.z));
        Show(FindLandingSite(sim,t.site));Print(t.site);
    }
};
} // namespace flightnav

int main(int argc,char** argv) { return flightnav::Cases<flightnav::Native>(argc,argv); }