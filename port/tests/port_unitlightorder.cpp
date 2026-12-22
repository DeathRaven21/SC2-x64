#include "unitlightorder_fixture.h"
#include "../src/moho/UnitLightCandidate.h"
#include "../src/moho/DynamicLightStorage.h"
#include "../src/moho/GameSort.h"

namespace lightorder {
using namespace Moho;
using namespace Moho::draw;
struct Native {
    TerrainLight lights[122]{};
    std::vector<const TerrainLight*> visible;
    std::vector<UnitLightCandidate> ranked;
    detail::GameSorter<decltype(ranked.begin()),std::less<>> sorter;

    void Insert(U i,U at,float radius,float distance,float alignment) {
        lights[i].radius=radius;
        const TerrainLight* light=lights+i;
        InsertLightRecord<4>(visible,at,i && i%7==2?visible[i/2]:light);
        if (i && i%4==1)
            InsertLightRecord<12>(ranked,at,ranked[i/2]);
        else InsertLightRecord<12>(ranked,i%3?i:at,UnitLightCandidate{light,distance,alignment});
        Show(U(visible.capacity())); Show(U(ranked.capacity()));
    }
    void Snapshot() const {
        for (auto* light:visible) Show(U(light-lights));
        for (auto item:ranked) {
            Show(U(item.light-lights)); Show(Bits(item.distance)); Show(Bits(item.alignment));
        }
    }
    void Heap() {
        for (int n=int(ranked.size()),i=n/2;i-->0;) sorter.Sift(ranked.begin(),i,n,ranked[i]);
    }
    void Drain() {
        for (int n=int(ranked.size());n>1;--n) sorter.PopHeap(ranked.begin(),ranked.begin()+n);
    }
    void Sort(U budget) { GameSort(ranked.begin(),ranked.end(),int(budget)); }
    static void Limits() {
        auto test=[](auto fn,U n) {
            try { fn(n); } catch (const std::length_error& e) {
                Check(!std::strcmp(e.what(),"vector<T> too long"));
                return;
            }
            std::abort();
        };
        test(SimVectorAppendCapacity<12>,0x15555555);
        test(SimVectorAppendCapacity<4>,0x3fffffff);
    }
};
} // namespace lightorder

int main(int argc,char** argv) { return lightorder::Cases<lightorder::Native>(argc,argv); }