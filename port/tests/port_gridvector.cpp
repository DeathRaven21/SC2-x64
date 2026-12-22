#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/PositionQuery.h"
#include "gridvector_fixture.h"

namespace gridvector {
using namespace Moho;
struct Native {
    std::vector<SkirmishPositions> v;
    Native(U n,U seed) {
        Reserve(n);
        for (U i=0;i<n;++i) {
            U s=seed+i;
            auto& grid=v.emplace_back();
            Point(&grid.center,s,0);
            grid.points.reserve(s%6+2);
            grid.points.resize(s%6);
            for (U j=0;j<grid.points.size();++j) Point(&grid.points[j],s,j+1);
            grid.jumps=int(s);grid.step=-int(s);
        }
    }
    void Reserve(U n) { ReserveSkirmishPositions(v,n); }
    void Insert(U at,U count,U src) {
        auto next=InsertSkirmishPositions(v,at,count,v[src]);
        Check(next==v.begin()+at);
    }
    void Assign(const Native& other) { v=other.v; }
    void Erase(U first,U last) { v.erase(v.begin()+first,v.begin()+last); }
    void Clear() { v.clear(); }
    static void Points(const std::vector<gpg::Vector3>& items) {
        Show(U(items.size()));Show(U(items.capacity()));
        for (auto& p:items) sticmd::Raw(&p,12);
    }
    void Query(U index) {
        AiSkirmishGlobalUtility global;
        global.mPositions.swap(v);
        PositionQuery query(nullptr);
        query.SetCandidates(global.mPositions[index].points);
        query.SetCandidates(query.mCandidates);
        Points(query.mCandidates);
        std::vector<gpg::Vector3> out;
        Check(global.CopyPositions(index,out));
        Points(out);
        Check(!global.CopyPositions(10,out));
        Points(out);
        global.mPositions.swap(v);
    }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        for (auto& grid:v) {
            sticmd::Raw(&grid.center,12);
            Points(grid.points);
            Show(U(grid.jumps));Show(U(grid.step));
        }
    }
    static void Limits() {
        Native d(1,0);
        try { d.Insert(0,0xffffffffu/36,0); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long" && d.v.size()==1);
            return;
        }
        std::abort();
    }
};
} // namespace gridvector

int main(int argc,char** argv) { return gridvector::Cases<gridvector::Native>(argc,argv); }
