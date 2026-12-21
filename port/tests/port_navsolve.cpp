#include "navwave_native.h"
#include "navsolve_fixture.h"
namespace navwave {
struct Search64 : Native {
    explicit Search64(const Search& d) : Native(d) {
        auto& s=route.State();
        grid.width=d.w;grid.height=d.h;grid.data=d.Data();
        s.mFlags19=d.extent&1;
        s.mExtent=d.extent;
        for (U i=0;i<d.num;++i) s.mStarts[i+1].mCell={d.starts[i].x,d.starts[i].z};
        if (d.num) {
            s.mStartMin={d.lo.x,d.lo.z};
            s.mStartMax={d.hi.x,d.hi.z};
        }
    }
    bool Advance(int& budget,bool limit) {
        route.State().mRemainingTicks=limit;
        return wave.Solve(route,budget);
    }
    void Starts(U) {
        for (auto& [id,start]:route.State().mStarts) Out(start.mCost);
    }
};
} // namespace navwave
int main(int argc,char** argv) { return navwave::SearchRun<navwave::Search64>(argc,argv); }
