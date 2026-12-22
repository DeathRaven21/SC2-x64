#include "defensesort_fixture.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/PlatoonNeuralRetreat.h"
#include "../src/moho/Unit.h"
#include <memory>

namespace defensesort {
using namespace Moho;
struct Native {
    Sample s;
    NeuralDefenseOrder compare;
    std::unique_ptr<Unit[]> units;
    std::vector<Unit*> order;
    static gpg::Vector3 Pos(Position p) { return {p.x,p.y,p.z}; }
    explicit Native(Sample d) : s(d),compare{Pos(d.Origin())},
                                units(new Unit[s.Count()+1]),order(s.Count()+1) {
        for (U i=0;i<s.Count();++i) {
            units[i].mVariable.mTransform28.position=Pos(s.At(i));
            order[i]=&units[i];
        }
    }
    U At(U k) const { return U(order[k]-units.get()); }
    U Before(U a,U b) { return compare(order[a],order[b]); }
    void Sort() { GameSort(order.begin(),order.begin()+s.Count(),int(s.Budget()),compare); }
    void Pop() {
        detail::GameSorter<decltype(order.begin()),NeuralDefenseOrder> sorter{compare};
        sorter.PopHeap(order.begin(),order.begin()+s.Count());
    }
};
} // namespace defensesort
int main(int argc,char** argv) { return defensesort::Cases<defensesort::Native>(argc,argv); }
