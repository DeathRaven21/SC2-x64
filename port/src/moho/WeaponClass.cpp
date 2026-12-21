#include "WeaponLua.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <unordered_set>
extern "C" {
#include <lua.h>
}

namespace Moho {
LuaMetatableFactory& UnitWeaponMethods() {
    static LuaMetatableFactory factory;                                        // 0x7e8d40, 0x107c980
    return factory;
}

namespace {
struct Stack {
    lua_State* state;
    int top=lua_gettop(state);
    ~Stack() { lua_settop(state,top); }
};

LuaObject ImportedClass(lua_State* L,const char* path,const char* name) {
    Stack restore{L};
    auto module=LuaImport(L,path);
    if (!module.Push() || !lua_istable(L,-1)) return LuaNil(L);
    return LuaRawField(LuaObject(L,-1),name);
}

// Explicit script modules publish the class on the first Weapons table
// reached by following metatables, independent of the __index method.
void Publish(const LuaObject& owner,const LuaObject& key,const LuaObject& prototype) {
    auto* L=owner.State();
    Stack restore{L};
    std::unordered_set<const void*> seen;
    if (!owner.Push()) return;
    while (lua_istable(L,-1) && seen.insert(lua_topointer(L,-1)).second) {
        lua_pushliteral(L,"Weapons");
        lua_rawget(L,-2);
        if (lua_istable(L,-1)) {
            if (key.Push() && prototype.Push()) lua_settable(L,-3);
            return;
        }
        lua_pop(L,1);
        if (!lua_getmetatable(L,-1)) return;
        lua_remove(L,-2);
    }
}

LuaObject GetWeaponClass(Unit& unit,const LuaObject& key) {                    // 0x7e8360, 0x7e9530
    std::vector<LuaObject> results;
    if (unit.Call("GetWeaponClass",results,key) && !results.empty()) return results.front();
    return LuaNil(key.State());
}
} // namespace

bool UnitWeapon::InitializeScript() {
    auto owner=mUnit->GetLuaObject();
    auto* L=owner.State();
    if (!L) return false;
    Stack restore{L};
    auto& bp=*mBlueprint;
    if (bp.mLabel.empty()) lua_pushnumber(L,float(mIndex));
    else lua_pushstring(L,bp.mLabel.c_str());
    LuaObject key(L,-1);
    lua_pop(L,1);
    if (!bp.mScriptModule.empty() && !bp.mScriptClass.empty() && LuaResourceExists(bp.mScriptModule.c_str())) {
        auto cls=ImportedClass(L,bp.mScriptModule.c_str(),bp.mScriptClass.c_str());
        if (LuaIsNil(cls)) return false;
        bool attached=Initialize(cls,owner);
        Publish(mUnit->GetLuaObject(),key,cls);
        return attached;
    }

    auto cls=GetWeaponClass(*mUnit,key);
    bool found=cls.Push() && lua_toboolean(L,-1);
    lua_settop(L,restore.top);
    if (!found) {
        auto label=bp.mLabel.empty() ? gpg::STR_Printf("%d",mIndex):gpg::STR_Printf("\"%s\"",bp.mLabel.c_str());
        auto* unitBP=mUnit->GetUnitBlueprint();
        gpg::LOG_Printf("%s:GetWeaponClass(%s) returned nil, falling back to Weapon",
                        unitBP ? unitBP->mBlueprintId.c_str():"",label.c_str());
        cls=ImportedClass(L,"/lua/sim/Weapon.lua","Weapon");
        if (LuaIsNil(cls)) {
            gpg::LOG_Printf(" can't find Weapon, using UnitWeapon directly");
            cls=UnitWeaponMethods().Get(L);                                     // 0x7e85d0
        }
    }
    return Initialize(cls,owner);
}
} // namespace Moho