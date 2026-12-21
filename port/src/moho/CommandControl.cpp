#include "CommandControl.h"
#include "AbilityBlueprint.h"
#include "CommandCostume.h"
#include "EntityScript.h"
#include "LuaObject.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
void SetCommandPaused(Unit& unit,bool pause) {
    auto& attrs=unit.GetAttributes();
    if (!(attrs.mCommandCaps&RULEUCC_Pause) && !(attrs.mToggleCaps&RULEUTC_GenericToggle)) return;
    auto& flags=unit.mUnitVariable.mFlags68;
    if (flags[3]!=pause) CallEntityMethod(unit,pause?"OnPaused":"OnUnpaused");
    flags[3]=pause;
    flags[4]=true;
    unit.mVariable.mUnknown116=true;
}

bool HasAnyUnitState(const Unit& unit,std::uint64_t mask) {
    return (std::uint64_t(unit.mUnitVariable.mUnknown20)&mask)!=0;
}

UnitAbilityInfo* FindUnitAbility(Unit& unit,unsigned index) {
    auto& items=unit.mUnitVariable.mAbilities;
    return index<items.size()?&items[index]:nullptr;
}

UnitAbilityInfo* FindUnitAbility(Unit& unit,const std::string& id) {
    for (auto& item:unit.mUnitVariable.mAbilities)
        if (item.mBlueprint && item.mBlueprint->mResourceId.mName==id) return &item;
    return nullptr;
}

UnitAbilityInfo* FindUnitAbilitySlot(Unit& unit,const std::string& slot) {
    if (!slot.empty())
        for (auto& item:unit.mUnitVariable.mAbilities)
            if (item.mName==slot) return &item;
    return nullptr;
}

namespace {
struct RestoreStack {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreStack() { lua_settop(L,top); }
};
} // namespace

UnitAbilityInfo* SelectCommandAbility(Unit& unit,const LuaObject& data,bool allowSlot) {
    auto* L=data.State();
    if (!L) return nullptr;
    RestoreStack restore{L};
    if (!data.Push() || !lua_istable(L,-1)) return nullptr;
    // 0x6b0370 and 0x6d56c0 both call 0xecbce0, which ignores __index.
    lua_pushliteral(L,"AbilityId");
    lua_rawget(L,-2);
    if (allowSlot) {
        lua_pushliteral(L,"AbilitySlot");
        lua_rawget(L,-3);
    }
    int id=allowSlot?-2:-1;
    switch (lua_type(L,id)) {
    case LUA_TNUMBER: {
        // 0xecae50 truncates toward zero. Negative integer indices miss
        // the subsequent unsigned range check.
        const auto value=lua_tonumber(L,id);
        if (!(value>-1 && value<2147483648.0)) return nullptr;
        return FindUnitAbility(unit,unsigned(int(value)));
    }
    case LUA_TSTRING: return FindUnitAbility(unit,lua_tostring(L,id));
    default: return allowSlot && lua_type(L,-1)==LUA_TSTRING?FindUnitAbilitySlot(unit,lua_tostring(L,-1)):nullptr;
    }
}

bool CanStartAbility(Unit& unit,const LuaObject& data) {
    if (unit.IsBeingBuilt() || unit.mUnitVariable.mUnknown04[2]) return false;
    auto* info=SelectCommandAbility(unit,data,true);
    if (!info || !info->mBlueprint || !unit.mArmy || !unit.mSim) return false;
    auto& bp=*info->mBlueprint;
    if (!info->mEnabled || (unit.mArmy->GetNoRushTicks()>0 && !bp.mCanUseDuringNoRush) ||
        (!std::strcmp(bp.mBlueprintId.c_str(),"escapepod") && unit.mArmy->mVariable.mUnknown10E) ||
        !info->CanActivate(unit.mSim->mTick)) return false;
    if (bp.mCommandType==EACT_Toggle && info->mActivated &&
        info->mCommandTask && !info->mCommandTask->mDestroyed) {
        info->mCommandTask->Wake(0,false);
        return false;
    }
    for (auto& cond:bp.mActivationConditions) {
        if (cond.mConditionType==EAACT_BuildProgress &&
            (!unit.HasState(UNITSTATE_Building) ||
             !(unit.mUnitVariable.mUnknown2C[3]>bp.mActivateOnBuildProgress))) return false;
        if (cond.mConditionType==EAACT_CheckUnitState && HasAnyUnitState(unit,cond.mUnitStateMask))
            return false;
    }
    return true;
}

CUnitCostumeTask* CreateCommandCostume(Unit& unit,const LuaObject& data) {
    auto* L=data.State();
    if (!L) return nullptr;
    RestoreStack restore{L};
    if (!data.Push() || !lua_istable(L,-1)) return nullptr;
    CUnitCostumeTask::Names sets;
    lua_getfield(L,-1,"CostumeSets");
    if (lua_istable(L,-1)) {
        lua_pushnil(L);
        while (lua_next(L,-2)) {
            if (lua_type(L,-1)==LUA_TSTRING) sets.emplace_back(lua_tostring(L,-1));
            lua_pop(L,1);
        }
    }
    lua_pop(L,1);
    auto layer=UCL_Dynamic;
    lua_getfield(L,-1,"Layer");
    if (auto* text=lua_tostring(L,-1)) {
        auto ref=gpg::REF_Make(&layer);
        ref.mType->SetLexical(ref,text);
    }
    lua_pop(L,1);
    lua_getfield(L,-1,"ClearLayer");
    bool clear=lua_toboolean(L,-1);
    lua_getfield(L,-2,"Apply");
    // 0x6d5c16 takes the opposite branch from ClearLayer. Only nil
    // passes through ToBoolean. Any supplied value sets the flag to one.
    bool refresh=!lua_isnil(L,-1);
    return CreateCostumeTask(&unit,&sets,layer,clear,refresh);
}
} // namespace Moho
