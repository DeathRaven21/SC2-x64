#include "navpaths_fixture.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/PathObstacles.h"
#include <vector>

namespace navpaths {
using namespace Moho;
struct Native {
    NavigationManager manager;
    NavigationPaths& paths=manager.Paths();
    std::vector<std::shared_ptr<NavigationRoute>> kept;
    std::unique_ptr<PathObstacles> obstacles;
    void ReleaseGrids(U w,U h) {
        auto t=PMT_Land_Small_Water_Surface;
        paths.CreateCosts(t,w,h);
        paths.CreateRegions(t,w,h);
        for (auto* grid:{paths.Grids().Costs(t),paths.Grids().Regions(t)}) {
            Out(grid->width);Out(grid->height);Out(grid->data!=nullptr);
        }
        for (int i=0;i<2;++i) {
            paths.Clear();
            Out(paths.Grids().Costs(t)!=nullptr);Out(paths.Grids().Regions(t)!=nullptr);
        }
    }
    void Setup(const Case& d) {
        ReleaseGrids(3+d.seed%31,3+d.seed%27);
        std::vector<PathObstacles::Layer> layers;
        for (auto t:{PMT_Land_Small_Water_Surface,PMT_Land_Medium}) {
            auto* bytes=paths.CreateCosts(t,width,height);
            std::memcpy(bytes,d.costs,sizeof(d.costs));
            layers.push_back({width,height,bytes});
            if (d.region) std::memcpy(paths.CreateRegions(t,width,height),d.regions,sizeof(d.regions));
        }
        Out(paths.CreateCosts(PMT_Land_Medium,5,8)==layers[1].bytes);
        Out(paths.Grids().costs.size());Out(paths.Grids().regions.size());
        obstacles=std::make_unique<PathObstacles>(layers);
        paths.SetObstacles(obstacles.get());
    }
    void RequestRoute(const Request& r,bool explicitId,bool hold) {
        auto t=EPathMoveType(r.type);
        auto route=explicitId?paths.Create(t,{r.x,r.z},r.delay,r.id):
            manager.RequestRoute(t,{r.start.x,r.start.z},{r.x,r.z},r.delay);
        Out(bool(route));
        if (hold && route) kept.push_back(std::move(route));
    }
    void Sweep(U) { paths.CollectUnused(); }
    void Dump() {
        for (auto id:paths.Order()) {
            auto* r=paths.Route(id);
            auto& s=r->State();
            Out(id);Out(r->Id());Out(s.mType);
            Out(Pack({s.mRequested.x,s.mRequested.z}));Out(Pack({s.mGoalCell.x,s.mGoalCell.z}));
            Out(s.mRegion);Out(Bits(s.mGoal.x));Out(Bits(s.mGoal.z));
            Out(s.mFlags18);Out(s.mReuseRadius);Out(Pack({s.mMin.x,s.mMin.z}));Out(Pack({s.mMax.x,s.mMax.z}));
            Out(s.mRegions!=nullptr);Out(r->State().mActiveCosts==s.mCosts);Out(s.mPlanner==&manager);
        }
        Out(0);
    }
    void Block(Cell p) {
        Out(obstacles->Add({6,7},3,3,{}));
        auto* route=paths.Route(paths.Order().back());
        route->State().mObstacles={{1,2},{6,7}};
        route->State().mFlags18&=~0x40;
        route->CheckBlockage({p.x,p.z});
        Out(route->State().mFlags18);Out(route->State().mObstacles.size());
    }
    void Clear() {
        paths.Clear();
        for (auto& r:kept) {
            Out(r->State().mPlanner==nullptr);
            Out(r->State().mActiveCosts->At({2,2}));
        }
    }
};
} // namespace navpaths
int main(int argc,char** argv) { return navpaths::Run<navpaths::Native>(argc,argv); }
