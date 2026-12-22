#include "navowners_fixture.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/NavigationDirections.h"

namespace navowners {
using namespace Moho;
struct Native {
    NavigationManager manager;
    NavigationPaths& paths=manager.Paths();
    std::shared_ptr<PlannedRoute> route;
    std::weak_ptr<NavigationRoute> weak;
    std::weak_ptr<NavigationDirections> direction;
    std::vector<std::weak_ptr<NavigationRoute>> refs;
    bool clearWeak;
    explicit Native(const Input& d):clearWeak(d.limit&1) {
        paths.CreateCosts(EPathMoveType(0),width,height);
        paths.CreateRegions(EPathMoveType(0),width,height);
        route=paths.Create(EPathMoveType(0),{float(d.p.x),float(d.p.z)},1);
        weak=route;
        refs={weak,{},weak};
    }
    void Add(U id,Cell p) { route->State().mStarts[id].mCell={p.x,p.z}; }
    void Points(Input& d,U n) {
        auto& v=route->State().mObstacles;
        Out(v.empty());
        for (U i=0;i<n;++i) v.push_back({std::int16_t(d.Next()),std::int16_t(d.Next())});
        Out(v.size());
        for (auto p:v) Out(Pack({p.x,p.z}));
        v.clear();
        Out(v.empty());
    }
    void Assign(U id,bool publish,bool empty) {
        auto& s=route->State();
        if (!empty) {
            s.mDirectionStorage=std::make_shared<NavigationDirections>();
            s.mDirectionStorage->id=id;
            s.mDirectionStorage->Resize({3,3},7,7,{0,0});
            s.mPreviousDirections=&s.mDirectionStorage->grid;
            direction=s.mDirectionStorage;
        }
        if (publish) s.mDirections=s.mPreviousDirections;
    }
    void Snapshot() {
        const auto& s=route->State();
        auto put=[](SOCellPos p) { Out(Pack({p.x,p.z})); };
        Out(Bits(s.mGoal.x));Out(Bits(s.mGoal.z));
        put(s.mGoalCell);put(s.mRequested);put(FirstRouteStart(*route));
        Out(s.mRegion);Out(s.mSolverId);Out(RouteDirectionId(*route));Out(bool(s.mPlanner));
        for (auto* grid:{s.mRegions,s.mCosts,s.mActiveCosts,s.mPreviousDirections,s.mDirections})
            Out(grid!=nullptr);
        Out(!weak.expired());Out(!direction.expired());
    }
    void Clear() {
        auto& state=route->State();
        for (auto copy:{state.mRegionLayer,state.mCostLayer}) {
            if (!copy) std::abort();
            copy.reset();
            Out(!copy);
        }
        paths.Clear();
    }
    void Release() {
        route.reset();
        Out(weak.expired());Out(direction.expired());
        weak.reset();direction.reset();
        Out(direction.expired());
        Out(refs.front().expired());
        if (clearWeak) refs.clear();
    }
};
} // namespace navowners
int main(int argc,char** argv) { return navowners::Run<navowners::Native>(argc,argv); }
