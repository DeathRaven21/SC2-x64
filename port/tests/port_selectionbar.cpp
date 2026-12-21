#include "worldview_native.h"
#include "../src/moho/SelectionBar.h"
#include "selectionbar_fixture.h"

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n) {
    SelectionCase plan(n);
    Native driver(grid,rules);
    UserUnit units[24];
    driver.view.army=plan.focus;
    for (U i=0;i<plan.count;++i) {
        auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(plan.ordinal[i]));
        bp->mPhysics.mMotionType=ERuleBPUnitMovementType(Motion(n,plan.ordinal[i]));
        auto& u=units[i];
        u.mId={i};
        u.mBlueprint=bp;
        u.mUnitVariable.mAttributes.mBlueprint=bp;
        driver.view.selected.try_emplace(i,&u);
    }
    ui::SelectionBar bar;
    bool visible=bar.Refresh(driver.orders);
    std::printf("%u %u ",n,visible);
    if (visible) {
        for (U j=0;j<plan.scroll;++j) bar.Scroll(1);
        for (U j=0;j<n%3;++j) bar.Scroll(-1);
        std::printf("%u:%d%d ",bar.Offset(),bar.CanScrollLeft(),bar.CanScrollRight());
        for (auto& slot:bar.Slots()) if (slot.blueprint) {
            auto* domain=bar.Background(*slot.blueprint);
            auto texture=domain ? std::string(domain)+"_u.dds" : "empty.dds";
            std::printf("%s.dds:%u:%s ",slot.blueprint->mBlueprintId.c_str(),
                        slot.count,texture.c_str());
        }
        auto& a=bar.Slots()[plan.index];
        bar.Hover(a);
        std::printf("%u ",bar.Tooltip()?bar.Tooltip()->mId.value+1:0);
        bar.Hover({});
        U mask=~0u;
        char sound='.';
        if (a.blueprint) {
            mask=0;
            sound=plan.right?'-':'+';
            for (auto& e:bar.Members(a,plan.right)) mask|=1u<<e.first->mId.value;
        }
        std::printf("%u %c%08x",bar.Tooltip()?bar.Tooltip()->mId.value+1:0,sound,mask);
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
