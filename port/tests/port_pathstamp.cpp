#include "path_obstacles.h"
#include "../src/moho/PathObstacles.h"
#include "../src/moho/CommandGroups.h"
#include <windows.h>

namespace pathstamp {
using namespace Moho;
struct Native : Cost {
    PathObstacles obstacles{{{width,height,data[0]},{width,height,data[1]},{width,height,data[2]}}};
    static SOCellPos Cell(U pos) { return {std::int16_t(pos),std::int16_t(pos>>16)}; }
    bool Add(U pos,U w,U h,const std::vector<B>& stamp,bool) {
        return obstacles.Add(Cell(pos),w,h,stamp);
    }
    bool Contains(U pos) { return obstacles.Contains(Cell(pos)); }
    bool Restore(U pos,U layer) { return obstacles.RestoreLayer(Cell(pos),layer); }
    void Discard() { obstacles.Discard(); }
    auto Count() const { return obstacles.Count(); }
    bool Remove(U pos) { return obstacles.Remove(Cell(pos)); }
};
struct Events : PathObstacleEvents {
    int calls=0;
    void AdjustGroups(NavigationGroupPlanner&,SOCellPos center,SOCellPos low,SOCellPos high) override {
        if (calls++ || center.x!=5 || center.z!=5 || low.x!=2 || high.x!=8) std::abort();
    }
    void AdjustAgents(SOCellPos center,SOCellPos low,SOCellPos high) override {
        if (calls++!=1 || center.x!=5 || center.z!=5 || low.z!=3 || high.z!=8) std::abort();
    }
};
void NativeChecks() {
    Cost cost;
    Events events;
    NavigationGroupPlanner planner;
    PathObstacles d({{width,height,cost.data[0]}},&events);
    if (d.Add({24,18},6,5,{}) || d.Add({2,3},6,5,{1}) || d.Count()) std::abort();
    auto hash=cost.Hash();
    if (!d.Add({2,3},6,5,{},&planner) || events.calls!=2 || !d.Remove({2,3}) || hash!=cost.Hash())
        std::abort();
}
} // namespace pathstamp
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    pathstamp::NativeChecks();
    return pathstamp::Cases<pathstamp::Native>(argc,argv);
}
