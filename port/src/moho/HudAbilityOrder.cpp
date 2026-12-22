#include "HudAbilityOrder.h"
#include "AbilityBlueprint.h"
#include "UserCommandMode.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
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
} // namespace Moho::ui
