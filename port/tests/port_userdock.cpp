#include "worldview_native.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/UserFrame.h"
#include "userdock_fixture.h"
#include "gpg/Sort.h"

namespace worldselect {
static void CheckAttachments(Data& grid,RRuleGameRules* rules) {
    Native client(grid,rules);
    client.orders.entities.clear();
    client.orders.armies.clear();
    UserFrameReceiver receiver(client.orders,256,256);
    EntId id{42};
    SimFrame frame;
    auto& unit=frame.mNewUnits.emplace_back();
    unit.mEntity.mEntity=id;
    unit.mEntity.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(5));
    for (U n:{0u,4u,1u,12u,0u}) {
        auto& e=frame.mUpdates.mEntities.emplace_back();
        e.mId=id;
        e.mData.mAttachments.resize(n,{});
        receiver.Apply(frame);
        auto* view=receiver.FindUnit(id);
        if (!view || view->mAttachmentCount!=n) std::abort();
        frame.mNewUnits.clear();
        frame.mUpdates.mEntities.clear();
        ++frame.mBeat;
    }
    frame.mHiddenEntities.push_back(id);
    receiver.Apply(frame);
    if (receiver.FindUnit(id)) std::abort();
}

static void Case(Data& grid,RRuleGameRules* rules,U n) {
    DockCase plan(n);
    ScriptState ui;
    auto* L=ui.Get();
    Native client(grid,rules);
    UserUnit units[unitCount];
    client.Apply(plan.queues);
    client.orders.entities.clear();
    client.view.army=plan.observer?~0u:0;
    if (plan.noOwner) client.orders.armies[0]=nullptr;
    client.view.lua=L;
    for (U i=0;i<unitCount;++i) {
        auto& unit=units[i];
        auto& p=plan.units[i];
        unit.mId={p.id};
        client.orders.entities[p.id]=&unit;
        unit.mPosition={p.position[0],p.position[1],p.position[2]};
        unit.mAttachmentCount=p.attached;
        unit.mLayer=ELayer(p.layer);
        unit.mDead=p.dead;
        unit.mBeingBuilt=p.building;
        unit.mBlueprint=static_cast<RUnitBlueprint*>(rules->AtOrdinal(p.ordinal));
        unit.mBlueprint->AsUnit()->mTransport.mStorageSlots=int(plan.capacity);
        unit.mUnitVariable.mFlags68[2]=p.busy;
        unit.mUnitVariable.mAttributes.mCommandCaps=ERuleBPUnitCommandCaps(p.caps);
        unit.mQueue=std::make_unique<UserCommandQueue>(unit,client.db);
        if (p.queued) unit.mQueue->Add(*client.commands[i%4],3);
        if (p.selected) client.view.selected.try_emplace(i,&unit);
    }
    client.orders.onIssued=[](const auto& selected,const SUnitCommand&,bool) {
        Show(0xc01);
        for (auto* unit:selected) Show(unit->mId.value);
    };
    LuaInitGroups groups;
    UserOrderLuaBindings bindings(groups,client.orders);
    groups.user.Apply(L);
    Show(n);
    if (ui.Run(plan.script,"@dock")) {
        std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
        std::abort();
    }
    if (lua_gettop(L)) std::abort();
    for (auto& unit:units) {
        Show(U(unit.mQueue->Commands().size()));
        for (auto& link:unit.mQueue->Commands()) {
            Show(link.Get()->mConstant.mId);
            Show(link.Get()->Type());
        }
    }
    CheckSort(n,[](Candidate* first,Candidate* last,U budget,bool capacity) {
        gpg::sort_detail::SortRange(first,last,budget,[&](auto& a,auto& b) {
            if (capacity && a.slots!=b.slots) return a.slots>b.slots;
            return a.distanceSquared<b.distanceSquared;
        });
    });
    std::putchar('\n');
}
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::records);
    catalog.Publish();
    worldselect::Data grid;
    worldselect::CheckAttachments(grid,catalog.rules.get());
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules.get(),i);
}
