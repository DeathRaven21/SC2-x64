#include "PlatoonFormationLua.h"
#include "AiBrainLuaInternal.h"
#include "AniLuaInternal.h"
#include "CategoryLua.h"
#include "GameSort.h"
#include "GridLine.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "Platoon.h"
#include "Unit.h"
#include <cmath>
#include <cstring>

namespace Moho {
namespace {
using ani_lua::Invoke;

std::string TextAt(lua_State* L,int row,int key) {
    lua_rawgeti(L,row,key);
    auto* text=lua_tostring(L,-1);
    std::string value=text ? text:"";
    lua_pop(L,1);
    return value;
}

int CanConsiderFormingPlatoon(lua_State* L) {                                 // 0x84da00
    CPlatoon::Require(L,1);
    auto* prefix=ai_lua::String(L,3);
    lua_pushboolean(L,lua_istable(L,2) &&
        !_strnicmp(prefix,TextAt(L,2,1).c_str(),std::strlen(prefix)));
    return 1;
}

// The Lua form uses a blueprint ID or a category object. Each row
// independently selects from the unassigned units still in the pool.
struct Filter {
    lua_State* L;
    int index;
    int Count(const CPlatoon& pool) const {
        if (lua_type(L,index)==LUA_TSTRING) return pool.Count(lua_tostring(L,index));
        return pool.Count(AsEntityCategory(LuaObject(L,index)));
    }
    void Select(const CPlatoon& pool,int limit,UnitSet& out) const {
        if (lua_type(L,index)==LUA_TSTRING) pool.Select(lua_tostring(L,index),limit,out);
        else pool.Select(SQUADCLASS_Unassigned,AsEntityCategory(LuaObject(L,index)),limit,out);
    }
};

int ScaledCount(lua_State* L,int row,int key) {
    lua_rawgeti(L,row,key);
    int count=LuaArgument(L,-1).ToInteger();
    lua_pop(L,1);
    return FloorToInt(float(double(count)*LuaArgument(L,3).ToNumber()));
}

template<class Visit>
void Nearby(const CPlatoon& pool,Filter filter,Visit visit) {
    UnitSet units;
    filter.Select(pool,1000,units);
    auto center=SCR_ReadVector3(LuaObject(filter.L,4));
    auto radius=LuaArgument(filter.L,5).ToNumber();
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead() || unit->IsDestroyed() || unit->IsBeingBuilt()) continue;
        auto& p=unit->GetPosition();
        float dx=p.x-center.x,dz=p.z-center.z;
        visit(unit,dx*dx+dz*dz,radius);
    }
}

int CanFormPlatoon(lua_State* L) {                                            // 0x84dca0
    auto* pool=CPlatoon::Require(L,1);
    if (!lua_istable(L,2)) { lua_pushboolean(L,false);return 1; }
    bool local=lua_gettop(L)>4;
    bool any=false;
    int length=int(lua_objlen(L,2));
    for (int i=1;i<=length;++i) {
        lua_rawgeti(L,2,i);
        if (lua_istable(L,-1)) {
            int row=lua_gettop(L);
            lua_rawgeti(L,row,1);
            Filter filter{L,lua_gettop(L)};
            int minimum=ScaledCount(L,row,2);
            int count=0;
            if (!local) count=filter.Count(*pool);
            else Nearby(*pool,filter,[&](Unit*,float distance,float radius) {
                if (double(radius)>std::sqrt(double(distance))) ++count;
            });
            lua_pop(L,1);
            if (count<minimum) { lua_pushboolean(L,false);return 1; }
            any|=count!=0;
        }
        lua_pop(L,1);
    }
    lua_pushboolean(L,any);
    return 1;
}

void FillSquad(lua_State* L,CPlatoon& pool,CPlatoon& target,bool local) {
    int row=lua_gettop(L);
    lua_rawgeti(L,row,1);
    Filter filter{L,lua_gettop(L)};
    int limit=ScaledCount(L,row,3);
    auto formation=TextAt(L,row,5);
    ESquadClass kind{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&kind),TextAt(L,row,4).c_str());
    UnitSet picked;
    if (!local) filter.Select(pool,limit,picked);
    else {
        struct Candidate { Unit* unit; float distance; };
        std::vector<Candidate> candidates;
        Nearby(pool,filter,[&](Unit* u,float distance,float radius) {
            if (radius*radius>distance) candidates.push_back({u,distance});
        });
        GameSort(candidates.begin(),candidates.end(),int(candidates.size()),
                 [](auto a,auto b){ return a.distance<b.distance; });
        // The near path checks equality after insertion. A nonpositive
        // maximum therefore keeps every candidate in this path.
        int count=0;
        for (const auto& entry:candidates) {
            picked.Insert(entry.unit);
            if (++count==limit) break;
        }
    }
    lua_pop(L,1);
    pool.mArmy->RemoveFromPlatoon(picked);
    auto* squad=target.GetSquad(kind);
    if (!squad) squad=&target.AddSquad(kind,formation.c_str());
    squad->Add(target,picked);
}

int FormPlatoon(lua_State* L) {                                               // 0x84e910
    auto* pool=CPlatoon::Require(L,1);
    if (!lua_istable(L,2)) throw LuaRuntimeError("expected platoon template");
    bool local=lua_gettop(L)>4;
    int length=int(lua_objlen(L,2));
    auto pattern=TextAt(L,2,1);
    auto ai=TextAt(L,2,2);
    ScopedWeakPtr<CScriptObject> alive(pool);
    auto* target=pool->mArmy->MakePlatoon(pattern.c_str(),ai.c_str());
    if (alive.Get() && target) {
        for (int i=1;i<=length;++i) {
            lua_rawgeti(L,2,i);
            if (lua_istable(L,-1)) FillSquad(L,*pool,*target,local);
            lua_pop(L,1);
        }
    }
    ai_lua::Push(L,target);
    return 1;
}

const LuaBinding methods[]={
    {"CanConsiderFormingPlatoon","CPlatoon:CanConsiderFormingPlatoon()",Invoke<CanConsiderFormingPlatoon>},
    {"CanFormPlatoon","CPlatoon:CanFormPlatoon()",Invoke<CanFormPlatoon>},
    {"FormPlatoon","CPlatoon:FormPlatoon()",Invoke<FormPlatoon>},
};
} // namespace

PlatoonFormationLuaBindings::PlatoonFormationLuaBindings(LuaInitGroups& groups) {
    AI_LUA_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"CPlatoon",&PlatoonMethods()));
}
} // namespace Moho
