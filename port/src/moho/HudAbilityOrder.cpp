#include "HudAbilityOrder.h"
#include "AbilityBlueprint.h"
#include "UserCommandMode.h"
#include "HudCommandNames.h"
#include "UserWorldView.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
void ActivateOrder(UserOrderContext& orders,const std::string& name,const std::string& behavior) {
    auto cap=HudCommandCap(name);
    if (cap==RULEUCC_Invalid || cap==RULEUCC_Ability || behavior.empty()) return;
    auto names=HudCommandNames(unsigned(cap));
    if (names.empty()) return;
    if (behavior=="MomentaryOrderBehavior") {
        auto selected=orders.Selected();
        orders.Issue(selected,SUnitCommand(CommandForAction(cap)),true,false);
        return;
    }
    auto* L=orders.view.lua;
    if (!L) return;
    lua_newtable(L);
    lua_pushstring(L,names.front().c_str());
    lua_setfield(L,-2,"name");
    LuaObject data(L,-1);
    lua_pop(L,1);
    StartUserCommandMode(L,{"order",data});
}

void ActivateAbility(UserOrderContext& orders,const RAbilityBlueprint& bp) {
    auto* L=orders.view.lua;
    if (!L) return;
    auto type=bp.mCommandType;
    if (type!=EACT_Immediate && type!=EACT_Toggle && type!=EACT_CommandMode) return;

    lua_newtable(L);
    if (type==EACT_CommandMode) {
        lua_pushliteral(L,"RULEUCC_Ability");
        lua_setfield(L,-2,"name");
    }
    lua_pushstring(L,bp.mBlueprintId.c_str());
    lua_setfield(L,-2,"AbilityId");
    LuaObject data(L,-1);
    lua_pop(L,1);
    if (type==EACT_CommandMode) {
        StartUserCommandMode(L,{"order",data});
        return;
    }
    SUnitCommand command(UNITCOMMAND_Ability);
    command.mData=data;
    auto selection=orders.Selected();
    orders.Issue(selection,command,false,true);
}

bool CommandXtra(UserOrderContext& orders,int button,const RAbilityBlueprint* bp,
                 const std::string& name,const std::string& behavior) {
    if (button==1) {
        if (bp) ActivateAbility(orders,*bp);
        else ActivateOrder(orders,name,behavior);
    }
    return true;
}
} // namespace Moho::ui
