#include "worldview_native.h"
#include "../src/moho/UserBuildOptions.h"
#include "userupgrades_fixture.h"

namespace worldselect {
static void Dump(Native& driver,const QueuedUpgradeList& upgrades) {
    Show(U(upgrades.size()));
    for (auto* entry:upgrades) {
        U index=0;
        while (index<4 && driver.commands[index]->mConstant.mBlueprint!=entry) ++index;
        RequireUpgrade(index<4);
        Show(index);
    }
}
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    CapPlan plan(n);
    Native driver(grid,rules);
    driver.Apply(plan.p);
    Show(n);
    for (U slot=0;slot<3;++slot) {
        auto& unit=driver.units[slot];
        for (U j=0;j<ExtraCount(n,slot);++j)
            unit.mQueue->Add(*driver.commands[ExtraId(n,slot,j)],3);
        auto source=QueuedUpgrades(unit);
        unit.mQueue->Clear(4);
        Dump(driver,source);
        QueuedUpgradeList copy=source;
        copy.push_back(driver.commands[(n+slot)%4]->mConstant.mBlueprint->AsUnit());
        Dump(driver,copy);
        auto next=std::next(copy.begin());
        RequireUpgrade(copy.erase(copy.begin())==next);
        Dump(driver,copy);
        source.clear();
        RequireUpgrade(source.empty());
    }
    std::putchar('\n');
}
} // namespace worldselect

int main(int argc,char** argv) {
    Moho::CheckQueuedUpgradeCount(0x3ffffffeu);
    try {
        Moho::CheckQueuedUpgradeCount(0x3fffffffu);
        std::abort();
    } catch (const std::length_error& e) {
        worldselect::RequireUpgrade(!std::strcmp(e.what(),"list<T> too long"));
    }
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
