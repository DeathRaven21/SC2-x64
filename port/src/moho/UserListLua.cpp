#include "UserListLua.h"
#include "AniLuaInternal.h"
#include "ConstructionCargo.h"
#include "EntityBlueprint.h"
#include "UserWorldInput.h"
#include "GameRules.h"
#include "LuaTableInsert.h"
#include "UserSelectionInsert.h"
#include "UserEntityInsert.h"
#include "UserFrame.h"
#include "UnitEnums.h"
#include "UserOrder.h"
#include <cstdint>
#include <string>

namespace Moho {
namespace {
using ani_lua::Invoke;

UserOrderContext& Client(lua_State* L) {
    return *static_cast<UserOrderContext*>(LuaBindingContext(L));
}
int Count(lua_State* L) { return lua_istable(L,1) ? int(lua_objlen(L,1)) : 0; }
UserUnit* At(lua_State* L,int i) {
    lua_rawgeti(L,1,i);
    auto* unit=RequireScriptObject<UserUnit>(L,lua_gettop(L),true);
    lua_pop(L,1);
    return unit;
}

int ExecLuaInSim(lua_State* L) {                                              // 0xaaef30
    auto& client=Client(L);
    lua_settop(L,2);
    auto* name=lua_tostring(L,1);
    if (name && client.view.session) client.driver.ExecuteLua(name,LuaObject(L,2));
    return 0;
}

// Pause is an any-unit test. Both automatic modes require every live
// unit to be enabled, so an empty list reports true for either mode.
template<int bit> int GetMode(lua_State* L) {                                 // 0xaaf3c0, 0xaaf5e0, 0xab0040
    constexpr bool paused=bit==3;
    const int n=Count(L);
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (unit && !unit->mDead && unit->mUnitVariable.mFlags68[bit]==paused) {
            lua_pushboolean(L,paused);
            return 1;
        }
    }
    lua_pushboolean(L,!paused);
    return 1;
}

template<int bit> int SetMode(lua_State* L) {                            // 0xaaf7f0, 0xab0250
    auto& client=Client(L);
    const char* name=bit==3 ? "SetPaused" : bit==1 ? "SetAutoSurfaceMode" : "SetAutoMode";
    const char* value=LuaArgument(L,2).ToBoolean() ? "true" : "false";
    const int n=Count(L);
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (unit && !unit->mDead && client.view.session)
            client.driver.UnitCommand(unit->mId,name,value);
    }
    return 0;
}

template<int state> int State(lua_State* L) {                                 // 0xaafa40, 0xaafc40, 0xaafe40
    int result=0;
    for (int i=1;i<=Count(L);++i) {
        auto* unit=At(L,i);
        if (!unit) { result=0;break; }
        bool active=state<0 ? unit->mLayer==LAYER_Sub : unit->HasState(state);
        int value=active ? -1 : 1;
        if (i>1 && value!=result) { result=0;break; }
        result=value;
    }
    lua_pushnumber(L,result);
    return 1;
}

int GetFireState(lua_State* L) {                                             // 0xab04a0
    int result=3;
    const int n=Count(L);
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (!unit || unit->mDead) continue;
        const auto& attributes=unit->mUnitVariable.mAttributes;
        if (!(attributes.mCommandCaps&RULEUCC_RetaliateToggle)) continue;
        if (result==3) result=attributes.mFireState;
        else if (result!=attributes.mFireState) result=FIRESTATE_Mix;
    }
    lua_pushnumber(L,result==3 ? FIRESTATE_Mix : result);
    return 1;
}

template<bool cycle> int SetFireState(lua_State* L) {                         // 0xab06d0, 0xab0990
    auto& client=Client(L);
    EFireState state{};
    if constexpr (cycle) {
        int old=LuaArgument(L,2).ToInteger();
        state=EFireState(int(unsigned(old)+1u)%3);
    }
    const int n=Count(L);
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (!unit || unit->mDead || !client.view.session) continue;
        if constexpr (cycle) {
            auto ref=gpg::REF_Make(&state);
            auto text=ref.mType->GetLexical(ref);
            client.driver.UnitCommand(unit->mId,"SetFireState",text.c_str());
        } else if (auto* text=lua_tostring(L,2))
            client.driver.UnitCommand(unit->mId,"SetFireState",text);
    }
    return 0;
}

// The capability check uses an x86 32-bit shift. The active value is
// sign-extended before a 64-bit shift using the low byte of the index.
bool ScriptBit(const SSTIUnitVariableData& data,int bit) {
    const auto shift=static_cast<unsigned char>(bit);
    auto bits=std::uint64_t(std::int64_t(data.mUnknown1C));
    return shift<64 && ((bits>>shift)&1u);
}

template<bool toggle> int ScriptCommand(lua_State* L) {                       // 0xab0bb0, 0xab0e20
    int bit=LuaArgument(L,2).ToInteger();
    unsigned mask=1u<<(unsigned(bit)&31u);
    const int n=Count(L);
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (!unit || unit->mDead || !(unsigned(unit->mUnitVariable.mAttributes.mToggleCaps)&mask)) continue;
        const bool set=ScriptBit(unit->mUnitVariable,bit);
        if constexpr (toggle) {
            auto& client=Client(L);
            if (set==LuaArgument(L,3).ToBoolean() && client.view.session)
                client.driver.UnitCommand(unit->mId,"ToggleScriptBit",std::to_string(bit).c_str());
        } else if (set) {
            lua_pushboolean(L,1);
            return 1;
        }
    }
    if constexpr (toggle) return 0;
    lua_pushboolean(L,0);
    return 1;
}

int GetAttachedUnitsList(lua_State* L) {                                     // 0xab1340
    auto& client=Client(L);
    auto* frame=client.view.frames;
    if (!frame) return 0;
    const auto& records=frame->Entries();
    const int n=Count(L);
    lua_newtable(L);
    int index=0;
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (!unit || unit->mDead) continue;
        auto it=records.find(unit->mId.value);
        if (it==records.end() || it->second.object.get()!=unit) continue;
        const auto& attachments=it->second.data.mAttachments;
        for (std::size_t slot=0;slot<attachments.size();++slot) {
            auto* entity=FindUserAttachment(client.entities,attachments,slot);
            if (!entity || entity->mDead) continue;
            if (auto* child=entity->ToUserUnit())
                LuaTableInsert(L,child->Table(),++index);                     // 0xab152a
        }
    }
    return 1;
}

int GetAssistingUnitsList(lua_State* L) {                                    // 0xab1940
    auto& client=Client(L);
    auto* frame=client.view.frames;
    if (!frame) return 0;
    const int n=Count(L);
    lua_newtable(L);
    if (!client.rules || !client.player) return 1;
    const auto& staging=client.rules->LookupCategory("PODSTAGINGPLATFORM");
    const auto& pods=client.rules->LookupCategory("POD");
    auto matches=[](UserUnit* unit,const EntityCategory& category) {
        auto* bp=unit->mBlueprint;
        return bp && category.mSet.Contains(unsigned(bp->mBlueprintOrdinal));
    };
    UserSelection added;
    for (int i=1;i<=n;++i) {
        auto* source=At(L,i);
        if (!source || source->mDead || source->mBeingBuilt) continue;
        if (!matches(source,staging) && !matches(source,pods)) continue;
        // Each eligible source gets a fresh scene query. Preserve the first
        // encounter order across repeated inputs and self-matching pods.
        gpg::fastvector_n<void*,100> entities;
        frame->Scene().Query(0x100,entities);
        for (auto* object:entities) {
            auto* unit=static_cast<UserEntity*>(object)->ToUserUnit();
            if (!unit || unit->mDead || unit->mBeingBuilt) continue;
            auto* owner=client.player->Army((unit->mId.value>>20)&255);
            if (owner!=client.player->Army(client.view.army) || !matches(unit,pods)) continue;
            if (unit!=source && unit->mBuilder.Get()!=source) continue;
            if (InsertUserSelection(added,unit,unit).second)
                LuaTableInsert(L,unit->Table());
        }
    }
    return 1;
}

int GetArmyAvatars(lua_State* L) {                                           // 0xab1e40
    auto& client=Client(L);
    auto* army=client.player ? client.player->Army(client.view.army) : nullptr;
    if (!army) return 0;
    auto units=army->GetQuickSelect();
    if (units.empty()) lua_pushnil(L);
    else {
        // Only an empty source returns nil. Expired links leave an empty table.
        lua_createtable(L,int(units.size()),0);
        int index=0;
        for (auto& entry:units) {
            if (auto* unit=entry.Get()) {
                if (!unit->Table().PushArgument(L).State()) lua_pushnil(L);
                lua_rawseti(L,-2,++index);
            }
        }
    }
    return 1;
}

int AddSelectUnits(lua_State* L) {                                           // 0xab2ee0
    auto& client=Client(L);
    if (!client.view.session) return 0;
    UserSelection selected;
    auto& current=client.view.selected;
    for (auto it=current.begin();it!=current.end();) {
        if (auto* entity=it->second.Get()) {
            InsertUserSelection(selected,entity,entity);
            ++it;
        } else it=current.erase(it);
    }
    // Existing members stay selected. Only incoming units are checked,
    // and a nonselectable passenger does not select its transport here.
    const int n=Count(L);
    for (int i=1;i<=n;++i) {
        auto* unit=At(L,i);
        if (unit && unit->IsSelectable(client.rules))
            InsertUserSelection(selected,unit,unit);
    }
    client.Select(selected);
    return 0;
}

template<bool add> int ExtraSelect(lua_State* L) {                            // 0xab3140, 0xab3280
    auto& view=Client(L).view;
    if (!view.world || !view.session) return 0;
    auto* unit=RequireScriptObject<UserUnit>(L,1,true);
    auto& services=view.world->Services();
    if constexpr (add) ui::construction::SelectPassenger(L,services,unit);
    else ui::construction::RemovePassenger(L,services,unit);
    return 0;
}

int ClearExtraSelect(lua_State* L) {                                         // 0xab3510, 0xab3590
    auto& view=Client(L).view;
    if (view.world && view.session) ui::construction::ClearPassengers(L,view.world->Services());
    return 0;
}

const LuaBinding bindings[]{
    {"ExecLuaInSim","Execute some lua code in the sim",Invoke<ExecLuaInSim>},
    {"GetIsPaused","Is anyone ins this list builder paused?",Invoke<GetMode<3>>},
    {"GetIsAutoMode","See if anyone in the list is auto building",Invoke<GetMode<0>>},
    {"SetAutoMode","See if anyone in the list is auto building",Invoke<SetMode<0>>},
    {"GetIsSubmerged","Determine if units are submerged (-1), not submerged(1) or unable to tell (0)",Invoke<State<-1>>},
    {"IsHunkered","Determine if units are hunkered (-1), not hunkered(1) or unable to tell (0)",Invoke<State<UNITSTATE_Hunkered>>},
    {"IsJumping","Determine if units are jumping (-1), not jumping(1) or unable to tell (0)",Invoke<State<UNITSTATE_Jumping>>},
    {"GetIsAutoSurfaceMode","See if anyone in the list is auto surfacing",Invoke<GetMode<1>>},
    {"SetAutoSurfaceMode","See if anyone in the list is auto surfacing",Invoke<SetMode<1>>},
    {"GetFireState","Get the right fire state for the units passed in",Invoke<GetFireState>},
    {"ToggleFireState","Set the right fire state for the units passed in",Invoke<SetFireState<true>>},
    {"SetFireState","Set the specific fire state for the units passed in",Invoke<SetFireState<false>>},
    {"GetScriptBit","Get the state for the script big",Invoke<ScriptCommand<false>>},
    {"ToggleScriptBit","Set the right fire state for the units passed in",Invoke<ScriptCommand<true>>},
    {"SetPaused","Pause builders in this list",Invoke<SetMode<3>>},             // 0xab10f0
    {"GetAttachedUnitsList","Get a list of units blueprint attached to transports",Invoke<GetAttachedUnitsList>},
    {"GetAssistingUnitsList","Get a list of units assisting me",Invoke<GetAssistingUnitsList>},
    {"GetArmyAvatars","table GetArmyAvatars() - return a table of avatar units for the army",Invoke<GetArmyAvatars>},
    {"AddSelectUnits","Add these units to the currently Selected lists",Invoke<AddSelectUnits>},
    {"AddToSessionExtraSelectList","Add unit to the session extra select list",Invoke<ExtraSelect<true>>},
    {"RemoveFromSessionExtraSelectList","Remove unit from the session extra select list",Invoke<ExtraSelect<false>>},
    {"ClearSessionExtraSelectList","Clear the session extra select list",Invoke<ClearExtraSelect>}
};
} // namespace

UserListLuaBindings::UserListLuaBindings(LuaInitGroups& groups,UserOrderContext& orders) {
    UserUnit::RegisterReflection();
    UNIT_RegisterEnums();
    for (auto& fn:bindings)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"<global>",nullptr,&orders));
}
} // namespace Moho
