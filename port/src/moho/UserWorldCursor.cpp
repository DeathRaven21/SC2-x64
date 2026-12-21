#include "UserWorldView.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string CommandName(const LuaObject& data) {
    auto field=LuaRawField(data,"name");
    if (!field.Push()) return {};
    auto* L=field.State();
    auto* value=lua_tostring(L,-1);
    std::string name=value?value:"";
    lua_pop(L,1);
    return name;
}

bool CanCallTransport(const UserOrderContext& orders,UserEntity* target) {
    for (auto& item:orders.view.selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (unit && !(unit->mUnitVariable.mAttributes.mCommandCaps&RULEUCC_CallTransport))
            return false;
    }
    auto* unit=dynamic_cast<UserUnit*>(target);
    return unit && (unit->mUnitVariable.mAttributes.mCommandCaps&RULEUCC_Transport);
}

bool FormationAction(ERuleBPUnitCommandCaps action) {
    return action==RULEUCC_Move || action==RULEUCC_Attack;
}
} // namespace

WorldOrderEvent UserWorldView::PrimaryEvent(const WorldCursor& cursor,unsigned keys) const {
    return MakeEvent(cursor,keys,true);
}
WorldOrderEvent UserWorldView::SecondaryEvent(const WorldCursor& cursor,unsigned keys) const {
    return MakeEvent(cursor,keys,false);
}

WorldOrderEvent UserWorldView::MakeEvent(const WorldCursor& cursor,unsigned keys,bool primary) const {
    WorldOrderEvent event(cursor,keys);
    const auto army=mOrders.view.army;
    if (!cursor.valid || army>=mOrders.armies.size() || !mOrders.armies[army]) return event;
    auto mode=GetUserCommandMode(mOrders.view.lua);
    ApplyMode(event,mode,primary,true);
    event.commandId=cursor.hoveredCommand;
    return event;
}

void UserWorldView::ApplyMode(WorldOrderEvent& event,const UserCommandMode& mode,
                              bool primary,bool ping) const {
    auto* target=event.target.Get();
    if (mode.name.empty()) {
        if ((event.hoveredCommand>>24)!=0xff) event.kind=WorldOrderEvent::Edit;
        else if (primary || target) event.kind=WorldOrderEvent::Select;
    } else if (primary && mode.name=="order") {
        event.kind=WorldOrderEvent::Command;
        auto name=CommandName(mode.data);
        auto action=gpg::REF_Make(&event.action);                            // 0x9f6190
        if (!name.empty()) action.mType->SetLexical(action,name.c_str());
        if (event.action==RULEUCC_Move && target && target->HasCategory(mOrders.rules,"FACTORY"))
            event.kind=WorldOrderEvent::None;
        if (event.action==RULEUCC_Transport && CanCallTransport(mOrders,target))
            event.action=RULEUCC_CallTransport;
    } else if (mode.name=="build" || mode.name=="buildanchored") {
        auto name=CommandName(mode.data);
        if (mOrders.rules && !name.empty())
            event.blueprint=mOrders.rules->FindUnit(RResId(name.c_str()));
        if (event.blueprint)
            event.kind=mode.name=="build"?WorldOrderEvent::Place:WorldOrderEvent::Build;
    } else if (mode.name=="ping" && ping) event.kind=WorldOrderEvent::End;
}

WorldOrderEvent UserWorldView::CancelEvent(const WorldCursor& cursor,unsigned keys) const {
    WorldOrderEvent event(cursor,keys);
    if (!GetUserCommandMode(mOrders.view.lua).name.empty()) event.kind=WorldOrderEvent::Cancel;
    return event;
}

WorldOrderEvent UserWorldView::SelectionEvent(const WorldCursor& cursor,unsigned keys) const {
    WorldOrderEvent event(cursor,keys);
    if (cursor.valid && GetUserCommandMode(mOrders.view.lua).name.empty() &&
        (cursor.hoveredCommand>>24)==0xff) event.kind=WorldOrderEvent::Select;
    return event;
}

void UserWorldView::StartControllerOrder(const WorldOrderServices& services,
                                         const std::string& name,bool holdGround) {
    auto* L=mOrders.view.lua;
    auto current=GetUserCommandMode(L);
    if (current.name=="order" && CommandName(current.data)==name) EndUserCommandMode(L);
    if (holdGround) {
        auto selected=mOrders.Selected();
        EFireState state=FIRESTATE_HoldGround;
        auto ref=gpg::REF_Make(&state);                                        // 0x7d89c0
        auto value=ref.mType->GetLexical(ref);
        for (auto& item:selected)
            if (auto* unit=item.second.Get())
                mOrders.driver.UnitCommand(unit->mId,"SetFireState",value.c_str());
    }
    UserCommandMode command;
    command.name="order";
    if (L) {
        lua_newtable(L);
        lua_pushstring(L,name.c_str());
        lua_setfield(L,-2,"name");
        command.data=LuaObject(L,-1);
        lua_pop(L,1);
    }
    StartUserCommandMode(L,command);
    if (services.sound) services.sound("SC2/UI/Controller/snd_UI_controler_Dpad_Rollover");
}

void WorldOrderServices::CycleFormation() {
    if (formationCount>1) {
        spacing=0;
        formationId=(formationId+1)%formationCount;
    }
}

void UserWorldView::DispatchPair(const WorldOrderEvent& first,int firstInput,
                                 const WorldOrderEvent& second,int secondInput,
                                 WorldOrderServices& services) {
    if (FormationAction(first.action) && FormationAction(second.action)) {
        services.dragging=!mOrders.Selected().empty();
        if (!services.dragging) services.ResetFormation();
    }
    Dispatch(first,services,firstInput==6);
    Dispatch(second,services,secondInput==6 || secondInput==14);
    services.ResetFormation();
}
} // namespace Moho
