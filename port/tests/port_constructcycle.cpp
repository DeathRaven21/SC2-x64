#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/SpatialTree.h"
#include "../src/moho/UserWorldInput.h"
#include "constructcycle_fixture.h"

namespace worldselect {
struct Lens final : WorldCamera {
    float Distance() const override { return 32.75f; }
    void FocusSelection(const UserSelection& group,bool track,float range,float time) override {
        if (group.size()!=1) std::abort();
        Focus(group.begin()->second.Get()->mId.value,track,range,time);
    }
    void Orbit(float,float) override {}
    void Adjust(float) override {}
    void Pan(float,float) override {}
    void Reset() override {}
    void SetPointer(float,float) override {}
    void Zoom(float) override {}
    void SetStickStrength(float) override {}
    void CapturePointer(bool) override {}
};

static void Case(Data& grid,RRuleGameRules* rules,U n) {
    WheelPlan plan{n};
    Native driver(grid,rules);
    driver.Apply(plan.Setup());
    driver.view.army=plan.Away()?-1:0;
    auto& client=driver.orders;
    SpatialTree tree;
    std::vector<UserUnit> units(plan.Count()+1);
    std::vector<SpatialTreeEntry> entries(plan.Count());
    for (U i=0;i<units.size();++i) {
        auto& unit=units[i];
        auto* bp=static_cast<RUnitBlueprint*>(rules->AtOrdinal(plan.Ordinal(i)));
        unit.mId={plan.Id(i)};
        unit.mBlueprint=bp;
        unit.mUnitVariable.mAttributes.mBlueprint=bp;
        unit.mUnitVariable.mFlags68[2]=plan.Busy(i);
        unit.mQueue=std::make_unique<UserCommandQueue>(unit,driver.db);
        if (plan.Queued(i)) unit.mQueue->Add(*driver.commands[0],3);
        if (i<entries.size()) entries[i].Attach(tree,&unit,0x100);
    }

    ui::ConstructionHost host;
    host.controller=plan.Pad();
    ui::ConstructionController panel(host);
    panel.iconDirectory="wheel";
    auto* anchor=&units[plan.Anchor()];
    panel.builders.try_emplace(anchor,anchor);
    if (plan.Hover()) client.cursorTarget.Set(&units[(plan.Anchor()+1)%units.size()]);
    ui::Element controls[5][5];
    for (U i=0;i<5;++i) {
        auto* c=controls[i];
        for (U j=0;j<5;++j) c[j].visible=(n+i+j)%2;
        c[0].children.push_back(c+1);
        c[0].style.textures[0]="seed";
        c[2].children.push_back(c+3);
        c[4].style.opacity=.625f;
        panel.slots[i]={nullptr,c,c+2,c+4};
    }
    auto order=panel.BuilderOrder(client,tree);
    std::printf("%u %u %u",n,U(order.size()),U(order.capacity()));
    for (auto* u:order) std::printf(" %u",u->mId.value);
    panel.ShowBuilders(client,tree);
    for (auto& c:controls)
        DrawSlot(c[0].visible,c[1].visible,c[2].visible,c[3].visible,Opacity(c[4].style.opacity),
                 c[0].style.textures[0].c_str());

    Lens camera;
    ui::ConstructionController::Presentation view;
    view.radial=[](UserUnit* unit,unsigned) {
        PresentOne(unit->mId.value);
        return true;
    };
    client.allowEndMode=[&](bool end) {
        auto selection=client.Selected();
        if (selection.size()!=1) std::abort();
        SelectOne(selection.begin()->second.Get()->mId.value,end);
        return false;
    };
    if (n%3) {
        ui::ConstructionInput input(panel,client);
        input.presentation=view;
        input.radial.updates.world=&tree;
        input.camera=&camera;
        MauiEvent event;
        event.type=MET_JoystickButtonRelease;
        event.button=plan.Previous()?EMJB_LeftShoulder:EMJB_RightShoulder;
        if (input.Dispatch(ui::ConstructionAction::Button,controls[0][0],event)) std::abort();
    } else panel.CycleBuilder(client,tree,plan.Previous(),view,&camera);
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
