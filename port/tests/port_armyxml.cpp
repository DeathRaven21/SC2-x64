#include "freshscript.h"
#include "armyxml_fixture.h"
#include "../src/moho/ArmyStats.h"
#include <set>

namespace armyxml {
using namespace Moho;
struct Bindings {
    explicit Bindings(LuaInitGroups&) {}
};
static void OrderedKeys(const Trial& t) {
    std::set<U> keys;
    for (U i=0;i<25;++i) {
        auto [it,inserted]=keys.insert(t.Key(i));
        Show(*it);Show(inserted);
    }
    for (U key:keys) Show(key);
    for (auto it=keys.rbegin();it!=keys.rend();++it) Show(*it);
    auto first=std::next(keys.begin()),last=std::prev(keys.end());
    Verify(keys.erase(first,last)==last && keys.size()==2);
    Show(*keys.begin());Show(*last);
}
static void Play(Sim& sim,const Trial& t) {
    for (U j=0;j<t.count;++j) {
        auto* stats=sim.mArmies[j]->GetStats();
        t.Fill(j,[&](const char* name,float v){ stats->Set(name,v); },
            [&](const char* name,U i,float v){
                auto* bp=dynamic_cast<RUnitBlueprint*>(sim.mRules->AtOrdinal(i));
                Verify(bp);
                stats->AddBlueprintStat(name,bp,v);
            });
        auto* factory=dynamic_cast<RUnitBlueprint*>(sim.mRules->AtOrdinal(0));
        auto* tank=dynamic_cast<RUnitBlueprint*>(sim.mRules->AtOrdinal(1));
        Verify(factory && tank);
        Print(stats->ToXML(t.prefix),std::less<const RUnitBlueprint*>()(factory,tank));
    }
    OrderedKeys(t);
}
} // namespace armyxml

int main(int argc,char** argv) {
    return freshscript::Cases<armyxml::Trial,armyxml::Bindings>(argc,argv,armyxml::Play);
}
