#include "navobstaclemove_fixture.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/NavigationObstacles.h"

namespace navobstaclemove {
using namespace Moho;
SOCellPos CellAt(Cell p) { return {p.x,p.z}; }
void OutCell(SOCellPos p) { Out(Pack({p.x,p.z})); }
struct Native {
    NavigationManager manager;
    NavigationPaths& paths=manager.Paths();
    NavigationObstacles events{paths};
    std::unique_ptr<PathObstacles> obstacles;
    std::shared_ptr<PlannedRoute> routes[Trial::routes];
    NavigationAgent* agents[Trial::agents];
    PathGrid dirs;
    explicit Native(const Trial& d)
      : dirs{std::uint16_t(d.published==2?1:width),height,{},d.cost} {
        auto type=PMT_Land_Small_Water_Surface;
        auto* grid=paths.CreateCosts(type,width,height);
        std::memcpy(grid,d.cost,sizeof(d.cost));
        std::vector<PathObstacles::Layer> layers{{width,height,grid}};
        obstacles=std::make_unique<PathObstacles>(layers,&events);
        paths.SetObstacles(obstacles.get());
        for (U j=0;j<Trial::routes;++j) {
            routes[j]=paths.Create(type,{float(d.goals[j].x),float(d.goals[j].z)},3.5f+j,j+1);
            auto& s=routes[j]->State();
            s.mFlags18=d.flags[j];
            s.mRemainingTicks=B((d.seed>>j)%3);
            s.mExtent=int(d.seed+j);s.mEstimate=int(d.seed-j);
            s.mStartMin=CellAt(d.low);s.mStartMax=CellAt(d.high);
        }
        if (d.published) routes[1]->State().mDirections=&dirs;
        for (U j=0;j<Trial::agents;++j) {
            auto& a=manager.CreateAgent({float(d.points[j].x),float(d.points[j].z)},{1,0});
            agents[j]=&a;
            manager.ChangeAgentLayer(a,j%3);
            a.mCosts=paths.Grids().Costs(type);
            a.mPositionFlags=0;
            if (d.handles&(1u<<j)) {
                U k=j%2?2:0;
                a.mRoutes[(d.slotMask&(1u<<j))?0:1]=routes[k];
                AddRouteStart(*routes[k],a.mAgentId,CellAt(d.sources[j]),false);
            }
        }
    }
    void Stamp(const Trial& d) {
        Out(obstacles->Add(CellAt(d.low),d.dx,d.dz,d.stamp,d.group?&manager:nullptr));
    }
    static void Entries(const NavigationRouteState& s) {
        Out(s.mObstacles.size());Out(s.mObstacles.capacity());
        for (auto p:s.mObstacles) OutCell(p);
    }
    void Output() {
        for (auto* a:agents) {
            Out(a->mAgentId);Out(a->mPositionFlags&3);
            Out(Bits(a->mPosition.x));Out(Bits(a->mPosition.z));
            OutCell(a->mCell);OutCell(a->mPreviousCell);Out(a->mUnknown28);
            Out(bool(a->mRoutes[0]));Out(bool(a->mRoutes[1]));
        }
        for (auto& r:routes) {
            auto& s=r->State();
            Out(s.mFlags18);Out(RouteNeedsRefresh(*r));
            OutCell(s.mRequested);OutCell(s.mGoalCell);
            Out(Bits(s.mGoal.x));Out(Bits(s.mGoal.z));OutCell(s.mMin);OutCell(s.mMax);
            Out(s.mRemainingTicks);Out(s.mExtent);Out(s.mEstimate);Out(Bits(float(s.mReuseRadius)));
            OutCell(s.mStartMin);OutCell(s.mStartMax);
            for (auto* a:agents) OutCell(RouteStart(*r,a->mAgentId));
            Entries(s);
        }
    }
    void Grow(const Trial& d) {
        for (U j=0;j<1+d.seed%53;++j)
            AppendRouteObstacle(*routes[1],CellAt(d.points[j%Trial::agents]));
        Entries(routes[1]->State());
    }
};
} // namespace navobstaclemove

int main(int argc,char** argv) { return navobstaclemove::Run<navobstaclemove::Native>(argc,argv); }
