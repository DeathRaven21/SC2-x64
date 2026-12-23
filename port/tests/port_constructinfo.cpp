#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/WeaponBlueprint.h"
#include "constructinfo_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    InfoPlan p(n);
    Native driver(grid,rules);
    driver.Apply(p.plan);
    driver.view.army=p.Focus()?0u:~0u;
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
    auto& unit=driver.units[0];
    unit.mUnitVariable.mAttributes.mBlueprint=&owner;
    auto& values=unit.mUnitVariable.mAttributes.mValues;
    values[14]=p.rate;values[21]=p.energy;values[22]=p.mass;values[23]=p.duration;
    driver.army.mEconomy.mValues[0]={p.supplyEnergy,p.supplyMass,0};
    product.mDefense.mMaxHealth=p.Health();
    product.mPhysics.mMaxSpeed=p.Speed();
    std::vector<std::unique_ptr<RWeaponBlueprint>> weapons;
    for (U i=0;i<p.Count();++i) {
        auto& w=weapons.emplace_back(std::make_unique<RWeaponBlueprint>("test",rules));
        w->mInitiallyDisabled=p.Disabled(i);
        w->mDamage=p.Damage(i);
        w->mMaxRadius=p.Range(i);
        product.mResolvedWeapons.push_back(w.get());
    }
    ui::Scene scene;
    ui::Element controls[std::size(infoNames)];
    scene.visible=scene.active=true;
    ui::ConstructionHost host;
    host.controller=true;
    ui::ConstructionController panel(host);
    panel.scene=&scene;
    if (p.Current()) panel.builders.try_emplace(&unit,&unit);
    for (U i=0;i<std::size(infoNames);++i) {
        auto& c=controls[i];
        c.name=infoNames[i];
        c.visible=false;
        c.style.color=0x101+i;
        if (i<8 && p.Filled()) panel.radialItems[i]=&product;
        if (p.Present(i)) scene.AddLayer(c);
    }
    std::printf("%u ",n);
    ui::ConstructionInput input(panel,driver.orders);
    input.color=Warning;
    auto report=[&](ui::ConstructionAction action) {
        bool result=input.Dispatch(action,controls[p.Slot()],MauiEvent{});
        InfoState(result,input.hovered==&product,controls[10].visible);
        for (U i=8;i<std::size(infoNames);++i) InfoLabel(controls[i].style.text.c_str(),controls[i].style.color);
    };
    report(ui::ConstructionAction::Select);
    report(ui::ConstructionAction::Deselect);
    std::puts("");
    product.mResolvedWeapons.clear();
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
