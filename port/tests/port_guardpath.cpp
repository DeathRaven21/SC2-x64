#include "cmdpath_native.h"
#include "guardpath_fixture.h"
#include "../src/moho/PathSearch.h"
#include "../src/moho/NavigationAgent.h"

namespace cmdpath {
struct Guard : Native {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    void Adjust(Data& d,Pair from,Pair to,U span,bool absent) {
        SOCellPos origin{std::int16_t(d.originX),std::int16_t(d.originZ)};
        regions[d.type]={width,height,origin,d.regions[d.type]};
        costs[d.type]={width,height,origin,d.costs[d.type]};
        SOCellPos a{from.x,from.z},b{to.x,to.z};
        auto type=EPathMoveType(d.type);
        Result(1,from,to);Show(span);Show(d.limit);
        bool region=PathSearch(regions[d.type]).AdjustRegions(a,b);
        Result(region,{a.x,a.z},{b.x,b.z});
        bool cost=region && PathSearch(costs[d.type]).AdjustPair(a,b,d.limit,span);
        Result(cost,{a.x,a.z},{b.x,b.z});a={from.x,from.z};b={to.x,to.z};
        auto ok=AdjustPathPair(sim,type,a,b,span,d.limit);
        Result(ok,{a.x,a.z},{b.x,b.z});
        agent.mCell={from.x,from.z};
        actor.mNavigationAgent=absent?nullptr:&agent;
        actor.mUnitVariable.mPathMove=type;
        b={to.x,to.z};
        ok=AdjustUnitPath(sim,actor,b,span,d.limit);
        Result(ok,{agent.mCell.x,agent.mCell.z},{b.x,b.z});
    }
};
} // namespace cmdpath
int main(int argc,char** argv) { return cmdpath::Pairs<cmdpath::Guard>(argc,argv); }
