#include "worldview_native.h"
#include "../src/moho/ConstructionCatalog.h"
#include "constructioncatalog_fixture.h"

namespace worldselect {
static void SetCategory(EntityCategory& cat,RRuleGameRules* rules,U mask) {
    cat=EntityCategory{};
    cat.mHelper.mRules=rules;
    for (U i=0;i<8;++i) if ((mask>>i)&1) cat.mSet.Add(i);
}
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    CapPlan plan(n);
    using namespace ui::construction;
    Native driver(grid,rules);
    for (U i=0;i<3;++i) plan.p.units[i].category=(n+i)%8;
    driver.Apply(plan.p);
    RUnitBlueprint* records[8]{};
    for (U i=0;i<8;++i) {
        auto* bp=records[i]=dynamic_cast<RUnitBlueprint*>(rules->AtOrdinal(i));
        bp->mGeneral.mBuildIconSortPriority=Priority(n,i);
        if (i<4) SetCategory(bp->mEconomy.mBuildable,rules,plan.build[i]);
    }
    auto trace=[](const Choices& v) {
        for (auto* bp:v) std::printf("%d",bp->mBlueprintOrdinal);
        std::putchar(' ');
    };
    SetCategory(driver.army.mCategories[1],rules,plan.army);
    std::printf("%u ",n);
    for (U i=0;i<3;++i) {
        auto& unit=driver.units[i];
        auto& attrs=unit.mUnitVariable.mAttributes;
        attrs.mBlueprint=plan.available[i] ? unit.mBlueprint->AsUnit() : nullptr;
        unit.mUnitVariable.mFlags68[5]=(n+i)%17==5;
        SetCategory(attrs.mCategory,rules,plan.blocked[i]);
        std::printf("%u:",unsigned(Eligible(unit,rules,(n/8)%2 ? ~0u : 0)));
        trace(Options(driver.orders,&unit));
    }
    Choices entries;
    for (U i=0;i<n%97;++i) entries.push_back(records[Sequence(n,i)]);
    Sort(entries);
    trace(entries);
    for (U i=0;i<8;++i) {
        U mask=0;
        for (U j=0;j<8;++j)
            if (Accepts(ui::ConstructionTab(i),*records[j])) mask|=1u<<j;
        std::printf("%02x ",mask);
    }
    std::puts("");
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::trayRecords);
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
