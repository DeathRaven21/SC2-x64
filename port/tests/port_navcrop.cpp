#include "navcrop_fixture.h"
#include "../src/moho/NavigationManager.h"

namespace navcrop {
using namespace Moho;
struct Native : NavigationRoute {
    PathGrid full;
    void CheckBlockage(SOCellPos) override {}
    explicit Native(const Input& d):full{width,height,{d.origin.x,d.origin.z},d.cost} {
        auto& s=State();
        s.mActiveCosts=s.mCosts=&full;
        s.mMin={d.low.x,d.low.z};s.mMax={d.high.x,d.high.z};
        s.mFlags18=d.limit;
    }
    void Line(Cell a,Cell b) { Out(RouteLineBlocked(full,{a.x,a.z},{b.x,b.z})); }
    void Crop(U op,Cell a,Cell b,U margin) {
        if (op&1) CropRouteCosts(*this,{a.x,a.z},{b.x,b.z},margin);
        else CropRouteBounds(*this,{a.x,a.z},{b.x,b.z},margin);
    }
    void Goal(Cell p) {
        SOCellPos start{};
        Out(SetRouteGoal(*this,{float(p.x),float(p.z)},start,false));
    }
    void Dump() {
        const auto& s=State();
        auto& g=*s.mActiveCosts;
        GridData(g.width|(U(g.height)<<16),Pack({g.origin.x,g.origin.z}),g.data,
                 U(g.width)*g.height,s.mFlags18,&g==&full);
    }
};
static void CheckOwners() {
    NavigationManager agents;
    auto& paths=agents.Paths();
    auto* bytes=paths.CreateCosts(EPathMoveType(0),width,height);
    std::memset(bytes,1,width*height);
    auto route=paths.Create(EPathMoveType(0),{5,5},1);
    auto& s=route->State();
    std::weak_ptr<NavigationPathLayer> full=s.mCostLayer;
    CropRouteCosts(*route,{2,3},{8,9},1);
    std::weak_ptr<NavigationPathLayer> previous=s.mCostLayer;
    paths.Clear();
    if (previous.expired() || full.expired()) std::abort();
    CropRouteCosts(*route,{3,4},{7,8},1);
    if (!previous.expired() || s.mActiveCosts->At({5,5})!=1) std::abort();
    previous=s.mCostLayer;
    SOCellPos start{};
    if (!SetRouteGoal(*route,{20,18},start,false) ||
        s.mActiveCosts!=s.mCosts || !previous.expired()) std::abort();
    route.reset();
    if (!full.expired()) std::abort();
}
} // namespace navcrop
int main(int argc,char** argv) {
    navcrop::CheckOwners();
    return navcrop::Run<navcrop::Native>(argc,argv);
}
