#include "UserCommandMode.h"
#include "EntityBlueprint.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "LuaUtility.h"
#include "LuaVectors.h"
#include "ScriptColor.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr const char* mode="/lua/ui/game/commandmode.lua";
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
template<class E> void SetEnum(lua_State* L,const char* key,E value) {
    auto ref=gpg::REF_Make(&value);
    auto name=ref.mType->GetLexical(ref);
    lua_pushstring(L,name.c_str());
    lua_setfield(L,-2,key);
}
void SetValue(lua_State* L,int table,const char* name,const LuaObject& value) {
    if (value.PushArgument(L).State()) lua_setfield(L,table,name);
    lua_settop(L,table);
}
bool PushMethod(lua_State* L,const char* path,const char* name) {
    auto imported=LuaImport(L,path);
    if (!imported.Push()) return false;
    LuaObject module(L,-1);
    lua_pop(L,1);
    return LuaRawField(module,name).Push();
}
} // namespace

LuaObject UserCommandEvent(UserOrderContext& context,const UserOrderContext::Units& units,
                           const SUnitCommand& order,bool clear) {
    auto* L=context.view.lua;
    if (!L) return {};
    Stack stack{L};
    lua_createtable(L,0,6);
    int result=lua_gettop(L);
    lua_createtable(L,int(units.size()),0);
    int index=0;
    for (auto* unit:units) {
        ++index;
        if (unit && unit->Table().PushArgument(L).State()) lua_rawseti(L,-2,index);
    }
    lua_setfield(L,result,"Units");
    lua_pushstring(L,order.mBlueprint?order.mBlueprint->mBlueprintId.c_str():"");
    lua_setfield(L,result,"Blueprint");
    lua_createtable(L,0,3);
    int target=lua_gettop(L);
    SetEnum(L,"Type",order.mTarget.mType);                                    // 0xa49d60
    if (order.mTarget.mType==STITARGET_Entity) {
        auto id=order.mTarget.mEntity.value;
        auto it=context.entities.find(id);                                   // 0xa8fd10
        if (it!=context.entities.end() && it->second) {
            lua_pushstring(L,std::to_string(static_cast<int>(id)).c_str());
            lua_setfield(L,target,"EntityId");
            SetValue(L,target,"Position",SCR_VectorObject(L,it->second->mPosition));
        }
    } else SetValue(L,target,"Position",SCR_VectorObject(L,order.mTarget.mPosition));
    lua_setfield(L,result,"Target");
    if (order.mData.State()) SetValue(L,result,"LuaParams",LuaCopyObject(order.mData,L));
    SetEnum(L,"CommandType",order.mType);
    lua_pushboolean(L,clear);
    lua_setfield(L,result,"Clear");
    return LuaObject(L,result);
}

bool GetUserOption(lua_State* L,const char* key) {
    if (!L) return false;
    Stack stack{L};
    if (!PushMethod(L,"/lua/user/prefs.lua","GetOption")) return false;
    lua_pushstring(L,key);
    return !lua_pcall(L,1,1,0) && lua_toboolean(L,-1)!=0;
}

UserCommandMode GetUserCommandMode(lua_State* L) {
    UserCommandMode result;
    if (!L) return result;
    Stack stack{L};
    if (!PushMethod(L,mode,"GetCommandMode") || lua_pcall(L,0,2,0)) return result;
    // The original accepts both strings and numbers, and keeps only a
    // table in the second result slot. A copy shares the underlying table.
    if (lua_isstring(L,-2)) result.name=lua_tostring(L,-2);
    if (lua_istable(L,-1)) result.data=LuaObject(L,-1);
    return result;
}

void StartUserCommandMode(lua_State* L,const UserCommandMode& command) {
    if (!L) return;
    Stack stack{L};
    if (!PushMethod(L,mode,"StartCommandMode")) return;
    lua_pushstring(L,command.name.c_str());
    if (!command.data.PushArgument(L).State()) lua_pushnil(L);
    lua_pcall(L,2,0,0);                                                       // 0xa49190
}

void StartUserCursorText(lua_State* L,float x,float y,const char* text,unsigned color,
                         float duration,bool centered) {
    if (!L) return;
    Stack stack{L};
    if (!PushMethod(L,"/lua/ui/uimain.lua","StartCursorText")) return;
    lua_pushnumber(L,x);
    lua_pushnumber(L,y);
    lua_pushstring(L,text);
    if (!SCR_ColorObject(L,color).Push()) return;
    lua_pushnumber(L,duration);
    lua_pushboolean(L,centered);
    lua_pcall(L,6,0,0);                                                       // 0xa493f0
}

void StopUserCursorText(lua_State* L) {
    if (!L) return;
    Stack stack{L};
    if (PushMethod(L,"/lua/ui/uimain.lua","StopCursorText")) lua_pcall(L,0,0,0);
}

void EndUserCommandMode(lua_State* L) {
    if (!L) return;
    Stack stack{L};
    if (PushMethod(L,mode,"EndCommandMode")) {
        lua_pushboolean(L,false);
        lua_pcall(L,1,0,0);                                                  // 0xa2f2e0
    }
}

void OnUserCommandIssued(UserOrderContext& context,const UserOrderContext::Units& units,
                         const SUnitCommand& order,bool clear) {
    auto event=UserCommandEvent(context,units,order,clear);
    auto* L=event.State();
    if (!L) return;
    Stack stack{L};
    if (PushMethod(L,mode,"OnCommandIssued") && event.Push()) lua_pcall(L,1,0,0);
}

LuaObject VerifyScriptCommand(UserOrderContext& context,const UserOrderContext::Units& units,
                              const SUnitCommand& order,bool clear) {
    auto event=UserCommandEvent(context,units,order,clear);
    auto* L=event.State();
    if (!L) return {};
    Stack stack{L};
    if (!PushMethod(L,"/lua/user/UserScriptCommand.lua","VerifyScriptCommand") || !event.Push())
        return event;
    // 0xa3d31d continues at 0xa3d323, copying the input table on error.
    if (lua_pcall(L,1,1,0)) return event;                                 // 0xa492e0
    return LuaObject(L,-1);
}

LuaObject VerifyScriptCommand(UserOrderContext& context,const UserSelection& selection,
                              const SUnitCommand& order,bool clear) {
    UserOrderContext::Units units;
    units.reserve(selection.size());
    for (const auto& item:selection)
        if (auto* unit=dynamic_cast<UserUnit*>(item.second.Get())) units.push_back(unit);
    return VerifyScriptCommand(context,units,order,clear);
}
} // namespace Moho
