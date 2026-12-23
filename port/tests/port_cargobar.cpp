#include "worldview_native.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/ScriptState.h"
#include "cargobar_fixture.h"
extern "C" {
#include <lua.h>
}

namespace worldselect {
static void Case(Data& grid,RRuleGameRules* rules,U n,ScriptState& ui) {
    Manifest m(n);
    Native driver(grid,rules);
    auto plan=Tray(n);
    plan.units[0].category=m.carrier;
    driver.Apply(plan);
    auto* L=driver.view.lua=ui.Get();
    if (ui.Run("result=''","@reset")) std::abort();
    for (U i=0;i<16;++i) {
        auto* record=dynamic_cast<RUnitBlueprint*>(rules->AtOrdinal(i));
        record->mPhysics.mMotionType=ERuleBPUnitMovementType(Motion(n,i));
        record->mPhysics.mBuildOnLayerCaps=ELayer(Layer(n,i));
    }
    STIAttachments attachments;
    UserUnit passengers[Manifest::capacity];
    WorldOrderServices view;
    for (U i=0;i<Manifest::capacity;++i) {
        auto& p=passengers[i];
        p.mId={100+i};
        p.mBlueprint=dynamic_cast<RUnitBlueprint*>(rules->AtOrdinal(m.type[i]));
        p.mDead=m.dead>>i&1;
        p.mBeingBuilt=m.building>>i&1;
        driver.orders.entities[p.mId.value]=&p;
        if (m.selected>>i&1) view.cargo.try_emplace(&p,&p);
        if (i<m.size) {
            SSTIEntityAttachInfo link{{m.id[i]}};
            attachments.InsertRange(attachments.end(),&link,&link+1);
        }
    }
    ui::ConstructionHost host;
    ui::ConstructionController panel(host);
    panel.builders.try_emplace(driver.units,driver.units);
    panel.tab=ui::ConstructionTab::Storage;
    ui::ConstructionInput input(panel,driver.orders);
    input.services=&view;
    std::printf("%u ",n);
    for (U step=0;step<3;++step) {
        panel.RefreshCargo(driver.orders,attachments);
        auto groups=ui::construction::Cargo(driver.orders,attachments,m.offset);
        for (const auto& g:groups) {
            const auto& row=panel.cargo.at(g.blueprint->mBlueprintId);
            if (row.count!=g.count || row.passengers.size()!=g.passengers.size()) std::abort();
            for (auto& p:g.passengers) if (!row.passengers.count(p.first)) std::abort();
            auto* domain=ui::construction::Domain(*g.blueprint);
            auto texture=domain ? std::string(domain)+"_u.dds" : "empty.dds";
            std::printf("pc_units/%s.dds:%s:%u%c ",g.blueprint->mBlueprintId.c_str(),
                        texture.c_str(),g.count,g.Marked(view)?'*':'-');
        }
        U bits=0;
        for (U i=0;i<Manifest::capacity;++i) if (view.cargo.count(&passengers[i])) bits|=1u<<i;
        std::printf("%x|",bits);
        if (groups.empty() || step==2) break;
        const auto& group=groups[n%groups.size()];
        if (n%2) {
            ui::Element button;
            MauiEvent event;
            event.keyCode=1;
            input.Build(button,group.blueprint,event);
        } else {
            ui::construction::ToggleCargo(driver.orders,view,driver.units[0],group);
        }
    }
    if (lua_gettop(L)) std::abort();
    lua_getglobal(L,"result");
    std::puts(lua_tostring(L,-1));
    lua_pop(L,1);
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::BarRecords().c_str());
    catalog.Publish();
    Moho::ScriptState ui;
    if (ui.Run(worldselect::cargoScript,"@cargo")) return 3;
    worldselect::Data grid;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i,ui);
}
