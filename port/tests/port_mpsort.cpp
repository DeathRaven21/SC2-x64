#include "mpsort_fixture.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/GameSort.h"
#include <optional>

namespace mpsort {
using namespace Moho;
static void Play(Trial t) {
    ArmyScore source;
    std::optional<SummaryPlayer> copy;
    {
        SummaryPlayer x;
        x.slot=t.Slot();x.name=t.Name(0);x.field20=t.Flag();x.factionIndex=t.Color();
        x.faction=t.Name(1);x.flag=t.Name(2);x.colorIndex=t.Army();x.score=FromBits(t.Score());
        x.team=t.Team();x.counters=&source;
        for (U j=0;j<3;++j) if (t.Detail(j)) x.detail[j][counters[j]]=FromBits(t.Value(j));
        copy.emplace(x);
    }
    auto& b=*copy;
    Dump(b.slot,b.name,b.field20,b.factionIndex,b.faction,b.flag,b.colorIndex,Bits(b.score),b.team,b.counters==&source);
    for (U j=0;j<3;++j) {
        Check(b.detail[j].size()==t.Detail(j));
        if (t.Detail(j)) std::printf(" %08x",Bits(b.detail[j].at(counters[j])));
    }
    SummaryPlayer rows[maxRows];
    std::vector<SummaryPlayer*> order;
    for (U j=0;j<maxRows;++j) {
        rows[j].score=FromBits(t.Key(j));
        if (j<t.Count()) order.push_back(&rows[j]);
    }
    std::printf(" %u%u",b(&b,rows),b(rows,&b));
    if (t.Heap()) GameSort(order.begin(),order.end(),0,b);
    else b.Sort(order);
    for (auto* p:order) std::printf(" %u",U(p-rows));
}
} // namespace mpsort
int main(int argc,char** argv) {
    return mpsort::Run(argc,argv,mpsort::Play);
}
