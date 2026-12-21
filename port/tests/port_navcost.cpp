#include "../src/moho/NavigationRouteCost.h"
#include "navcost_fixture.h"

namespace navcost {
struct Native : Moho::NavigationRoute {
    void CheckBlockage(Moho::SOCellPos) override { std::abort(); }
    void Add(U key,Cell p,U cost) { State().mStarts[key]={{p.x,p.z},std::uint16_t(cost)}; }
    U DropLast() {
        auto& entries=State().mStarts;
        while (!entries.empty()) entries.erase(std::prev(entries.end()));
        return entries.size();
    }
    U Get(U key,Cell p) { return Moho::RouteCostAt(*this,key,{p.x,p.z}); }
};
}
int main(int argc,char** argv) { return navcost::Run<navcost::Native>(argc,argv); }
