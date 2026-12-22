#include "positionquery_fixture.h"
#include "../src/moho/PositionFilters.h"
#include "../src/moho/PositionSort.h"
#include "../src/moho/GameSort.h"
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
    static void CheckUnwind() {
        Require(NextPositionFilterCapacity(0)==1);
        Require(NextPositionFilterCapacity(0x7fffffeu)==0x7ffffffu);
        try {
            NextPositionFilterCapacity(0x7ffffffu);
            Require(false);
        } catch (const std::length_error& error) {
            Require(!std::strcmp(error.what(),"vector<T> too long"));
        }
        struct Probe {
            int& budget;
            int& live;
            Probe(int& b,int& n) : budget(b),live(n) { ++live; }
            Probe(const Probe& p) : budget(p.budget),live(p.live) {
                if (!budget--) throw 1;
                ++live;
            }
            ~Probe() { --live; }
            bool operator()(const gpg::Vector3&) const { return true; }
        };
        int live=0,budget=100;
        {
            std::vector<PositionQuery::Predicate> v(4,Probe{budget,live});
            for (int i=0;i<5;++i) {
                budget=i;
                try {
                    InsertPositionFilter(v,2,v.back());
                    Require(false);
                } catch (int) {
                    Require(v.size()==4 && v.capacity()==4 && live==4);
                }
            }
        }
        Require(!live);
    }
    Native() {
        CheckUnwind();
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
    void Order(Point center,bool farthest,int mode) {
        auto& v=query->mCandidates;
        position_sort::Distance compare{V(center),farthest};
        if (v.size()>1) std::printf(" %d",int(compare(v[0],v[1])));
        if (mode) GameSort(v.begin(),v.end(),0,compare);
        else if (farthest) query->SortFarthest(V(center));
        else query->SortNearest(V(center));
    }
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
            InsertPositionFilter(copies,copies.size(),first);
        }
        for (auto& f:copies) std::putchar(f(V(origin)) ? '1':'0');
        for (U i=0;i<14;++i) {
            U size=U(copies.size()),at=i%3==0 ? size:i%3==1 ? 0:size/2;
            InsertPositionFilter(copies,at,copies[(i*7+1)%size]);
            std::printf(" %u/",U(copies.capacity()));
            for (auto& f:copies) std::putchar(f(V(origin)) ? '1':'0');
        }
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
