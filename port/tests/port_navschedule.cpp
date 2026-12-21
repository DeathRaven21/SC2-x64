#include "navschedule_fixture.h"
#include "../src/moho/NavigationDirections.h"
#include "../src/moho/NavigationManager.h"
namespace navschedule {
using namespace Moho;
struct Manager {
    NavigationManager agents;
    NavigationPaths& paths=agents.Paths();
    std::shared_ptr<NavigationRoute> hold[slots];
    bool reuse;
    explicit Manager(const Scene& d) : reuse(d.reuse) {
        std::memcpy(paths.CreateCosts(EPathMoveType(0),d.w,d.h),d.costs.data(),d.costs.size());
        paths.InitializeSolvers();
        paths.SetReuseEnabled(reuse);
        Priority(d.priority);
    }
    void Priority(bool enabled) { paths.SetPriorityEnabled(enabled); }
    void Tick(U tick) { paths.Update(tick); }
    void Drop(U j) { hold[j].reset(); }
    void Add(U j,const Order& o) {
        SOCellPos start{o.start.x,o.start.z};
        hold[j]=agents.RequestRoute(EPathMoveType(0),start,{float(o.goal.x),float(o.goal.z)},float(o.radius));
        if (!hold[j]) std::abort();
        hold[j]->State().mFlags18|=o.flags;
        if (!AddRouteStart(*hold[j],j+1,start,false)) std::abort();
    }
    void Dump(bool grid) {
        Out(reuse|unsigned(paths.PriorityEnabled())<<1);
        Out(paths.DirectionCount());Out(paths.ActiveCount());
        auto pack=[](SOCellPos p) { return Pack({p.x,p.z}); };
        for (auto i:paths.Order()) {
            auto* h=paths.Route(i);
            auto& s=h->State();
            Out(i);Out(h->Aliased());Out(s.mLastTick);
            Out(pack(s.mRequested));Out(pack(s.mGoalCell));Out(s.mFlags18);
            Out(s.mDelayTicks);Out(s.mRemainingTicks);
            Out(s.mExtent);Out(s.mEstimate);Out(s.mSolverId);
            Out(pack(s.mMin));Out(pack(s.mMax));Out(s.mStarts.size());
            for (auto& [key,start]:s.mStarts) { Out(key);Out(start.mCost); }
            auto* dir=s.mDirectionStorage.get();
            Out(bool(dir));
            if (!dir) continue;
            Out(dir->grid.width|(U(dir->grid.height)<<16));Out(pack(dir->grid.origin));
            Out(dir->id);Out(dir->flags);Out(s.mDirections==&dir->grid);
            if (grid) DumpGrid(dir->bytes.data(),dir->bytes.size());
        }
        Out(0);
    }
};
} // namespace navschedule
int main(int argc,char** argv) { return navschedule::Run<navschedule::Manager>(argc,argv); }
