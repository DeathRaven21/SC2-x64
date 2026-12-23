#include "HudAbilityOrder.h"
#include "AbilityBlueprint.h"
#include "UserCommandMode.h"
#include "HudCommandNames.h"
#include "UserWorldView.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
void TargetOrder(UserOrderContext& orders,const char* name) {
    auto* L=orders.view.lua;
    if (!L) return;
    lua_newtable(L);
    lua_pushstring(L,name);
    lua_setfield(L,-2,"name");
    LuaObject data(L,-1);
    lua_pop(L,1);
    StartUserCommandMode(L,{"order",data});
}
} // namespace

bool CommandButton(UserOrderContext& orders,const std::string& action,int button) {
    const char* order;
    if (action=="CommandAttack") order="RULEUCC_Attack";                        // 0xbce530
    else if (action=="CommandStop") {                                          // 0xbce600
        if (button==1) {
            auto selected=orders.Selected();
            orders.Issue(selected,SUnitCommand(UNITCOMMAND_Stop),true,false);
        }
        return true;
    } else if (action=="CommandPatrol") order="RULEUCC_Patrol";                // 0xbce6f0
    else if (action=="CommandAssist") order="RULEUCC_Guard";                   // 0xbce7c0
    else if (action=="CommandMove") order="RULEUCC_Move";                      // 0xbce890
    else return false;
    if (button==1) TargetOrder(orders,order);
    return true;
}

void ActivateOrder(UserOrderContext& orders,const std::string& name,const std::string& behavior) {
    if (!behavior.empty()) ActivateOrderMask(orders,unsigned(HudCommandCap(name)),behavior);
}

void ActivateOrderMask(UserOrderContext& orders,unsigned command,const std::string& behavior) {
    if (command==unsigned(RULEUCC_Invalid) || command==RULEUCC_Ability) return;
    auto names=HudCommandNames(command);
    if (names.empty()) return;
    if (behavior=="MomentaryOrderBehavior") {
        auto selected=orders.Selected();
        // The controller reads the first definition but converts the complete mask.
        auto type=CommandForAction(ERuleBPUnitCommandCaps(command));
        orders.Issue(selected,SUnitCommand(type),true,false);
        return;
    }
    TargetOrder(orders,names.front().c_str());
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
    // The command payload uses the reflected resource ID at +0x64.
    // Matching against buttons uses the base blueprint ID at +0x08.
    lua_pushstring(L,bp.mResourceId.mName.c_str());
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
