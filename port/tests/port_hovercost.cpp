#include "worldview_native.h"
#include "../src/moho/ConstructionBar.h"
#include "../src/moho/ConstructionTip.h"
#include "hovercost_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    TipCase p(n);
    Native driver(grid,rules);
    driver.Apply(p.plan);
    driver.view.army=0;
    auto& owner=*static_cast<RUnitBlueprint*>(rules->AtOrdinal(p.builder));
    auto& product=*static_cast<RUnitBlueprint*>(rules->AtOrdinal(p.target));
    owner.mBuild.mExcludedBuildModifiers=EntityCategory{};
    if (p.skip) owner.mBuild.mExcludedBuildModifiers.mSet.Add(p.target);
    product.mDisplay.mDisplayName="Research kit";
    product.mDescription="Upgrade";
    auto& economy=product.mEconomy;
    economy.mEnergyValue=p.costEnergy;
    economy.mMassValue=p.costMass;
    economy.mBuildTime=p.time;
    for (U i=0;i<3;++i) {
        auto& unit=driver.units[i];
        auto& values=unit.mUnitVariable.mAttributes.mValues;
        values[14]=p.rate; values[21]=p.energy; values[22]=p.mass; values[23]=p.duration;
        auto& upgrades=unit.mUnitVariable.mUpgrades;
        UnitUpgrade item{(n+i)%9==5,(n+i)%7 ? "MoDuLe" : "other"};
        upgrades.InsertRange(upgrades.end(),&item,&item+1);
        if ((n+i)%5==3) unit.mQueue->Add(*driver.commands[2],3);
    }
    auto builders=ui::construction::Builders(driver.orders);
    if (!p.enabled || builders.empty()) {
        std::puts("-");
        return;
    }
    auto cost=ui::ConstructionTip::Describe(nullptr,builders,product,{p.supplyEnergy,p.supplyMass,0});
    gpg::Rect2i bg{132,455,721,550},slot{p.left,p.top,p.right,p.bottom};
    auto rect=ui::ConstructionTip::Position(slot,p.bar?&bg:nullptr,{0,0,p.width,p.height});
    PrintTip(rect.x0,rect.y0,rect.x1-rect.x0,rect.y1-rect.y0,cost.title,cost.role,
             cost.mass,cost.energy,cost.time,cost.shortMass,cost.shortEnergy);
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
