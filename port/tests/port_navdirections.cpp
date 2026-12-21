#include "navwave_native.h"
#include "navdirections_fixture.h"
#include "../src/moho/NavigationDirections.h"

namespace navwave {
struct Directions64 : Native {
    NavigationDirections dir;
    std::vector<SOCellPos> path;
    explicit Directions64(const Search& d) : Native(d) { route.State().mExtent=d.extent; }
    void Solve(const Search&) {
        int budget=40000;
        Out(wave.Solve(route,budget));
    }
    void Lowest(U i) { Out(wave.Lowest(i)); }
    void Build(Cell a,Cell b,Cell goal,B fill,bool full) {
        SOCellPos p{goal.x,goal.z};
        if (full) dir.Resize(p,width,height,{a.x,a.z});
        else dir.Resize(p,{a.x,a.z},{b.x,b.z});
        auto& g=dir.grid;
        Out(g.width|(U(g.height)<<16));Out(dir.bytes.size());Out(Pack({g.origin.x,g.origin.z}));
        Out(Pack({dir.target.x,dir.target.z}));Out(dir.flags);
        std::fill(dir.bytes.begin(),dir.bytes.end(),fill);
        dir.Build(wave,p);
        Out(dir.flags);
        std::fwrite(dir.bytes.data(),1,dir.bytes.size(),stdout);
    }
    void Trace(Cell p,unsigned limit) {
        Out(dir.Trace(path,{p.x,p.z},limit));
        Out(path.size());
        for (auto q:path) Out(Pack({q.x,q.z}));
    }
    void Name(B d) { std::fwrite(dir.Name(d),1,2,stdout); }
};
} // namespace navwave
int main(int argc,char** argv) { return navwave::DirectionsRun<navwave::Directions64>(argc,argv); }
