#include "worldview_native.h"
#include "../src/moho/ConstructionBar.h"
#include "constructionbar_fixture.h"

namespace worldselect {
static void SetCategory(EntityCategory& cat,RRuleGameRules* rules,U mask) {
    cat=EntityCategory{};
    cat.mHelper.mRules=rules;
    for (U i=0;i<16;++i) if ((mask>>i)&1) cat.mSet.Add(i);
}
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    using namespace ui::construction;
    Native driver(grid,rules);
    driver.Apply(Tray(n));
    auto& unit=driver.units[0];
    std::printf("%u ",n);
    for (auto t:Tabs(unit,rules)) if (t!=ui::ConstructionTab::None)
        std::printf("%u:%s ",unsigned(t),Label(t));
    if (n&1) unit.mAlternateQueue=std::make_unique<UserCommandQueue>(unit,driver.db);
    auto& queue=n&1 ? *unit.mAlternateQueue : *unit.mQueue;
    for (U i=0;i<n%24;++i) {
        SSTICommandConstantData data;
        data.mId=int(i+100);
        data.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(Product(n,i)));
        auto& cmd=driver.db.Create(data,true,1);
        cmd.SetType(2,EUnitCommandType(Command(n,i)));
        cmd.mVariable.mUnknown64=Number(n,i);
        cmd.mVariable.mUnknown68=Price(n,i,0);
        cmd.mVariable.mUnknown6C=Price(n,i,1);
        queue.Add(cmd,3);
    }
    auto groups=ProductionGroups(unit);
    for (size_t i=0;i<13 && i<groups.size();++i) {
        auto& g=groups[groups.size()-1-i];
        std::printf("pc_units/%s.dds:%d:%d:%08x ",g.blueprint->mBlueprintId.c_str(),
                    g.last,g.count,g.red ? 0xffff0000u : 0xffffffffu);
    }
    auto* bp=unit.mBlueprint->AsUnit();
    unit.mUnitVariable.mAttributes.mBlueprint=bp;
    SetCategory(driver.army.mCategories[1],rules,Allowed(n));
    SetCategory(unit.mUnitVariable.mAttributes.mCategory,rules,0);
    SetCategory(bp->mEconomy.mBuildable,rules,65535);
    for (U i=0;i<16;++i) {
        auto* record=dynamic_cast<RUnitBlueprint*>(rules->AtOrdinal(i));
        record->mGeneral.mBuildIconSortPriority=Priority(n,i);
        record->mPhysics.mMotionType=ERuleBPUnitMovementType(Motion(n,i));
        record->mPhysics.mBuildOnLayerCaps=ELayer(Layer(n,i));
    }
    if (n%4) for (U i=0;i<2;++i) {
        auto& items=unit.mUnitVariable.mUpgrades;
        UnitUpgrade item{bool((n>>2)&1),i && n%5 ? "MoDuLe" : "other"};
        items.InsertRange(items.end(),&item,&item+1);
    }
    auto strip=BuildStrip(driver.orders,{&unit},ui::ConstructionTab((n/2)%6),StripOffset(n));
    std::printf("|%d%d ",int(strip.Previous()),int(strip.Next()));
    for (auto& item:strip.items) if (item.blueprint) {
        auto texture=item.domain ? std::string(item.domain)+"_u.dds" : "empty.dds";
        char mark=!item.acquired?'-':item.pending?'g':'y';
        std::printf("pc_units/%s.dds:%s:%d%c ",item.blueprint->mBlueprintId.c_str(),
                    texture.c_str(),int(!item.acquired),mark);
    }
    std::puts("");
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
