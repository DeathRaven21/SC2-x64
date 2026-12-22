#include "ConstructionOrders.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"
#include "UserSelectionInsert.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho::ui::construction {
namespace {
using Kind=ConstructionBar::Kind;
using Units=UserOrderContext::Units;
using Action=ConstructionBar::Action;

bool Production(const UserCommand& command) {
    auto type=command.Type();
    return type==UNITCOMMAND_BuildFactory || type==UNITCOMMAND_BuildMobile;
}

bool ModuleUnavailable(const UserUnit& unit,const RUnitBlueprint& bp) {
    if (unit.mQueue) for (auto& entry:unit.mQueue->Commands()) {
        auto* cmd=entry.Get();
        if (cmd && cmd->mConstant.mBlueprint==&bp && cmd->Count()>0) return true;
    }
    return !CanUpgrade(unit,bp.mBlueprintId);
}

// A queue group points at its last order, even when several copies of the
// same unit were requested separately. Decrement backwards through the
// group and stop before crossing a different blueprint (0xbdb680).
bool EditQueue(UserOrderContext& client,UserUnit& unit,const Action& a,Press press) {
    auto* queue=unit.mAlternateQueue?unit.mAlternateQueue.get():unit.mQueue.get();
    if (!queue || !a.blueprint || (!press.right && Category(*a.blueprint,"UPGRADEMODULE")))
        return false;
    int remaining=press.Quantity();
    bool reached=false,changed=false;
    auto& list=queue->Commands();
    for (auto i=list.size();i && remaining;--i) {
        auto* cmd=list[i-1].Get();
        if (!cmd || !Production(*cmd)) continue;
        if (!reached && (a.commandId!=-1 ? cmd->mConstant.mId!=a.commandId :
                                         cmd->mConstant.mBlueprint!=a.blueprint)) continue;
        if (cmd->mConstant.mBlueprint!=a.blueprint) break;
        reached=true;
        if (!press.right) {
            client.IncreaseCount(*cmd,remaining);
            return true;
        }
        auto count=std::min(remaining,cmd->Count());
        if (count>0) {
            client.DecreaseCount(*cmd,count);
            remaining-=count;
            changed=true;
        }
    }
    return changed;
}

Result Build(UserOrderContext& client,const Units& units,RUnitBlueprint& bp,Press press) {
    auto* L=client.view.lua;
    const bool module=Category(bp,"UPGRADEMODULE");
    if (!module && (bp.mPhysics.mMotionType==RULEUMT_None || Category(bp,"NEEDMOBILEBUILD"))) {
        if (!L) return Result::Ignored;
        // Use the same commandmode.lua as hotkeys and world-view placement.
        if (!GetUserCommandMode(L).name.empty()) EndUserCommandMode(L);
        lua_createtable(L,0,1);
        lua_pushstring(L,bp.mBlueprintId.c_str());
        lua_setfield(L,-2,"name");
        UserCommandMode mode{"build",LuaObject(L,-1)};
        lua_pop(L,1);
        StartUserCommandMode(L,mode);
        return Result::Placement;
    }
    // The PC construction menu issues one order per factory, with both
    // initial and remaining quantity (0xbda0a0). The Lua binding for repeated
    // IssueBlueprintCommand calls has a different batching contract.
    bool sent=false;
    for (auto* unit:units) {
        if (module && (!unit->HasCategory(client.rules,"FACTORY") || ModuleUnavailable(*unit,bp))) continue;
        auto* builder=unit->mBlueprint?unit->mBlueprint->AsUnit():nullptr;
        SUnitCommand order(UNITCOMMAND_BuildFactory);
        order.mBlueprint=&bp;
        order.mUnknown70=order.mUnknown74=module || (builder && builder->mBuild.mBuildSingle)?
                                           1:press.Quantity();
        client.Issue(Units{unit},order,false,false);
        sent=true;
    }
    return sent?Result::Changed:Result::Ignored;
}
} // namespace

Result Activate(ConstructionBar& bar,const Action& a,UserOrderContext& client,Press press) {
    if (a.kind==Kind::None) return Result::Ignored;
    Units units;
    bool selected=false;
    for (auto& entry:client.Selected()) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || unit->mDead || ((unit->mId.value>>20)&255u)!=client.view.army ||
            !Eligible(*unit,client.rules,client.view.army)) continue;
        if (unit->mId.value==bar.BuilderId()) selected=true;
        units.push_back(unit);
    }
    if (!selected) return Result::Ignored;
    if (a.kind==Kind::ContextQueueAction || (a.kind==Kind::ConstructUnit && press.right)) {
        bool changed=false;
        for (auto* u:units) if (EditQueue(client,*u,a,press)) changed=true;
        return changed?Result::Changed:Result::Ignored;
    }
    if (press.right) return Result::Ignored;
    switch (a.kind) {
    case Kind::ConstructionTabSelect:
        return bar.PickTab(a.index)?Result::Changed:Result::Ignored;
    case Kind::StripNavigateNext: case Kind::StripNavigatePrevious:
        return bar.Scroll(a.kind==Kind::StripNavigateNext?1:-1)?Result::Changed:Result::Ignored;
    case Kind::PauseConstruction: case Kind::RepeatQueue: {
        bool repeat=a.kind==Kind::RepeatQueue;
        auto flag=repeat?&UserUnit::mFlag220:&UserUnit::mFlag221;
        bool enabled=!std::all_of(units.begin(),units.end(),[&](UserUnit* u) {return u->*flag;});
        for (auto* u:units) {
            client.driver.UnitCommand(u->mId,repeat?"SetRepeatQueue":"SetPaused",enabled?"true":"false");
            u->*flag=enabled;
        }
        return Result::Changed;
    }
    case Kind::ConstructUnit: {
        if (!a.blueprint) break;
        auto options=Options(client,units.front());
        if (std::find(options.begin(),options.end(),a.blueprint)==options.end()) break;
        UserSelection builders;
        for (auto* unit:units) InsertUserSelection(builders,unit,unit);
        client.SetBuilders(builders);                                         // 0xbdacc7
        return Build(client,units,*a.blueprint,press);
    }
    default: break;
    }
    return Result::Ignored;
}
} // namespace Moho::ui::construction
