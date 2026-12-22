#include "../src/moho/ShadowHull.h"
#include "shadowhull_fixture.h"

namespace hulltest {
using namespace Moho::draw::shadow;
struct Native {
    HullVertex source[16];
    HullVertices points=HullVertices(8);
    U Size() const { return U(points.size()); }
    U Capacity() const { return U(points.capacity()); }
    bool Default(U i) const { return points[i].removed; }
    HullVertex Value(const Record& r) {
        HullVertex p;
        p.point={r.x,r.y};
        p.index=r.index;
        p.removed=r.removed!=0;
        p.source=source+r.source;
        return p;
    }
    void Set(U i,const Record& r) { points[i]=Value(r); }
    Record Get(U i) const {
        const auto& p=points[i];
        return {p.point.x,p.point.y,p.index,U(p.removed),U(p.source-source)};
    }
    void Resize(U count,Record r) { ResizeHull(points,count,Value(r)); }
    void Insert(U pos,U n,U alias) { InsertHull(points,pos,n,points[alias]); }
    void Erase(U first,U last) { points.erase(points.begin()+first,points.begin()+last); }
    void HeapAndPop() {
        Moho::detail::GameSorter<HullVertices::iterator,HullOrder> sorter;
        for (int j=int(Size()/2);j-->0;) sorter.Sift(points.begin(),j,int(Size()),points[j]);
        sorter.PopHeap(points.begin(),points.end());
    }
    void Sort(U budget) { SortHull(points,int(budget)); }
    static void Limits() {
        HullVertices buffer;
        buffer.reserve(12);
        ResizeHull(buffer,5);
        Check(buffer.size()==5 && buffer.capacity()==12 && buffer.front().removed);
        try { InsertHull(buffer,0,0x0ccccccc,{}); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && buffer.size()==5);
            return;
        }
        Check(false);
    }
};
} // namespace hulltest

int main(int argc,char** argv) { return hulltest::Run<hulltest::Native>(argc,argv); }
