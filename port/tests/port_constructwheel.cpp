#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/UISceneRadial.h"
#include "constructwheel_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    WheelPlan plan{n};
    TipCase cost(n);
    Native driver(grid,rules);
    driver.Apply(plan.Setup());
    ui::ConstructionHost host;
    host.controller=true;
    ui::ConstructionController panel(host);
    auto& unit=driver.units[0];
    unit.mUnitVariable.mUnknown2C[3]=plan.Percent();
    auto& v=unit.mUnitVariable.mAttributes.mValues;
    v[21]=cost.energy;v[22]=cost.mass;v[23]=cost.duration;
    driver.view.army=plan.Focus()?0u:~0u;
    driver.army.mEconomy.mValues[0]={cost.supplyEnergy,cost.supplyMass,0};
    RUnitBlueprint* records[8]{};
    for (U i=0;i<8;++i) {
        auto* bp=records[i]=static_cast<RUnitBlueprint*>(rules->AtOrdinal(i));
        bp->mEconomy.mEnergyValue=plan.CostEnergy(i);
        bp->mEconomy.mMassValue=plan.CostMass(i);
        bp->mEconomy.mBuildTime=cost.time;
    }
    unit.mUnitVariable.mAttributes.mBlueprint=unit.mBlueprint->AsUnit();
    if (plan.Current()) panel.builders.try_emplace(&unit,&unit);
    if (plan.Alternate()) unit.mAlternateQueue=std::make_unique<UserCommandQueue>(unit,driver.db);
    auto& queue=plan.Alternate() ? *unit.mAlternateQueue : *unit.mQueue;
    for (U i=0;i<plan.Size();++i) {
        SSTICommandConstantData data;
        data.mId=int(i+100);
        data.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(plan.Blueprint(i)));
        auto& cmd=driver.db.Create(data,true,1);
        cmd.SetType(2,EUnitCommandType(plan.Type(i)));
        cmd.mVariable.mUnknown64=plan.Amount(i);
        queue.Add(cmd,3);
    }
    ui::Scene scene;
    scene.active=scene.visible=true;
    panel.scene=&scene;
    ui::Element controls[Size];
    for (U i=0;i<Size;++i) {
        auto& c=controls[i];
        c.name=WheelKey(i);
        if (plan.Present(i)) scene.AddLayer(c);
        if (i<8) {
            controls[Group].children.push_back(&c);
            c.selectionIndex=int(i);
            if (plan.Filled(i)) panel.radialItems[i]=records[plan.Product(i)];
        }
        c.style.color=(i<8?0x800:0x900)+i;
        c.style.fill=.75f;
        c.style.text="seed";
    }
    controls[XButton].enabled=false;
    controls[XButton].style.opacity=0;
    controls[Group].style.widget.Radial().selected=plan.Selected();
    ui::ConstructionInput input(panel,driver.orders);
    input.hovered=plan.Hovered()?records[n%8]:nullptr;
    U refresh=0,writes=0;
    input.radial.refresh=[&](ui::Element&) { ++refresh; };
    input.radial.updates.label=[&](ui::Element& c,const std::string& text) {
        ++writes;
        c.style.text=text;
    };
    input.color=Color;
    input.RefreshQueue();
    std::printf("%u %u %u",n,refresh,writes);
    for (U i=0;i<8;++i) Cell(controls[Label+i].style.text.c_str(),controls[i].style.color,
                             BitsOf(controls[Progress+i].style.fill));
    Button(controls[XButton].enabled,BitsOf(controls[XButton].style.opacity),controls[XLabel].style.color);
    for (U i=Mass;i<=Time;++i) Cell(controls[i].style.text.c_str(),controls[i].style.color,0);
    std::puts("");
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::WheelRecords().c_str());
    catalog.Publish();
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
