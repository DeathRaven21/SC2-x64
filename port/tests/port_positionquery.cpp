#include "positionquery_fixture.h"
#include "../src/moho/PositionQuery.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/Sim.h"
#include <windows.h>

namespace position {
using namespace Moho;
inline gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    Byte data[width*width]{};
    PathGrid grid{width,width,{},data};
    PathGrids paths;
    Sim sim;
    CAiBrain brain;
    PositionQuery* query=nullptr;
    Native() {
        Grid(data);
        paths.regions={nullptr,&grid};
        sim.mPathGrids=&paths;
        brain.mSim=&sim;
        brain.StartPositionQuery();
        query=brain.mSkirmish->mPositionQuery.get();
        brain.StartPositionQuery();
        Require(query && query==brain.mSkirmish->mPositionQuery.get() && query->mBrain==&brain);
    }
    void Reset() {
        auto old=query->mResult;
        auto& fresh=brain.NewPositionQuery();
        Require(query==&fresh && query->mCandidates.empty() && query->mFilters.empty());
        Require(!std::memcmp(&old,&query->mResult,12));
    }
    void Set(const std::vector<Point>& points) {
        std::vector<gpg::Vector3> v;
        for (auto p:points) v.push_back(V(p));
        query->SetCandidates(v);
        query->SetCandidates(query->mCandidates);
    }
    void Sort(Point center) { query->SortNearest(V(center)); }
    void ShowOrder() {
        for (auto& v:query->mCandidates) std::printf(" %u",U(v.y));
    }
    void Within(Point origin,float r) { query->Within(V(origin),r); }
    void Outside(Point origin,float r) { query->Outside(V(origin),r); }
    void Unrestricted(Point) { query->Add([](const auto&) { return true; }); }
    void Reachable(Point p,int mode) { query->Reachable(V(p),EPathMoveType(mode)); }
    void Copies(Point origin) {
        std::vector<PositionQuery::Predicate> copies;
        for (auto& f:query->mFilters) {
            auto first=f;
            PositionQuery::Predicate second;
            second=first;
            first.swap(second);
            copies.push_back(first);
        }
        for (auto& f:copies) std::putchar(f(V(origin)) ? '1':'0');
        copies.clear();
        Require(copies.empty());
    }
    void Select() {
        auto& v=query->First();
        Require(&v==&query->mResult);
        Print({v.x,v.y,v.z});
    }
};
} // namespace position
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return position::Cases<position::Native>(argc,argv);
}
