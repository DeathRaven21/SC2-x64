#include "SimResume.h"
#include "SimPrecision.h"
#include "ArchiveFields.h"
#include "Entity.h"
#include "EntityDB.h"
#include "EntityIntel.h"
#include "EntitySpatial.h"
#include "GameRules.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "LuaVectors.h"
#include "SimArchive.h"
#include "SimBoot.h"
#include "SimLuaArchive.h"
#include <stdexcept>
#include <string>

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};

// RBlueprint::GetLuaObject indexes this cache by catalog ordinal. A save
// made with different game data can otherwise give a unit another weapon's
// table. Clearing the cache would leave the same wrong bits in EntityCategory.
void CheckBlueprintCatalog(Sim& s) {
    if (!s.mRules) return;
    auto* L=s.mLua;
    RestoreTop stack{L};
    lua_pushliteral(L,"__blueprints");
    lua_rawget(L,LUA_GLOBALSINDEX);
    if (!lua_istable(L,-1)) return;
    const int count=s.mRules->NextBlueprintOrdinal();
    for (int i=0;i<count;++i) {
        lua_rawgeti(L,-1,i);
        if (lua_istable(L,-1)) {
            lua_pushliteral(L,"BlueprintOrdinal");
            lua_rawget(L,-2);
            lua_pushliteral(L,"BlueprintId");
            lua_rawget(L,-3);
            if (lua_type(L,-2)==LUA_TNUMBER && lua_tonumber(L,-2)==i && lua_type(L,-1)==LUA_TSTRING) {
                auto* expected=s.mRules->AtOrdinal(i);
                const char* id=lua_tostring(L,-1);
                if (expected && *id && expected->mBlueprintId!=id)
                    throw std::runtime_error("Save uses a different blueprint catalog at slot "+
                        std::to_string(i)+" (expected "+expected->mBlueprintId+"). "
                        "Use the same game version, DLC and mods as the original match.");
            }
            lua_pop(L,2);
        }
        lua_pop(L,1);
    }
}

void Restored(Sim& s) {
    // The grid constructor restores dimensions, leaving the transient
    // counts empty. Reapply the nine slots once all armies are available.
    // EntityDB already rebuilt the bounded prop heap on adoption.
    for (auto& entry:s.mEntities->Entries()) {
        auto* e=entry.second;
        if (e && e->mSpatial && e->mSpatial->intel) e->mSpatial->intel->Add();
    }
    auto* L=s.mLua;
    RestoreTop stack{L};
    auto sync=LuaImportedField(L,"/lua/SimSync.lua","SyncPlayableRect");
    try {
        if (!sync.Push()) return;
        SCR_RectObject(L,s.mMap->PlayableArea()).PushArgument(L);
        if (LuaCallback(L,1,0,"SyncPlayableRect")) return;
    } catch (const std::runtime_error&) {                                      // 0x87711f
        return;
    }
    lua_pushliteral(L,"OnPostLoad");
    lua_rawget(L,LUA_GLOBALSINDEX);
    LuaCallback(L,0,0,"OnPostLoad");                                            // 0x877119
}

// LuaPlus GC command 10 completes outstanding collection and two cycles.
// Command 9 brackets deserialization with an inhibition counter. Stock Lua
// uses full collections and suspends automatic stepping during the read.
void Collect(lua_State* L) {
    lua_gc(L,LUA_GCCOLLECT,0);
    lua_gc(L,LUA_GCCOLLECT,0);
}
struct Pause {
    lua_State* L;
    explicit Pause(lua_State* state) : L(state) { lua_gc(L,LUA_GCSTOP,0); }
    ~Pause() { lua_gc(L,LUA_GCRESTART,0); }
};
} // namespace

bool SIM_SaveGameRecord(gpg::WriteArchive& a,Sim& sim) {
    if (!sim.mLua) throw std::logic_error("save requires a simulation VM");
    if (LuaImportedPredicate(sim.mLua,"/lua/sim/cinematics.lua","IsOpEnded")) return false;
    archive_fields::Field(a,sim);
    a.Reset(false);
    return true;
}

void SIM_LoadGameRecord(gpg::ReadArchive& a,SimBoot& boot) {
    SimPrecision precision;
    auto& s=boot.State();
    auto* L=s.mLua;
    if (!L) throw std::logic_error("load requires a simulation VM");
    // LuaFactory indices depend on this executable's registration order.
    // Read the entire saved table for archive references, then put the
    // current VM's cache back before any restored object can use it.
    auto globals=SimGlobals(L);
    auto factories=LuaRawField(globals,"__factory_objects");
    Collect(L);
    {
        Pause pause(L);
        archive_fields::Field(a,s);
        a.Reset(false);
        LuaRawAssign(globals,"__factory_objects",factories);
        CheckBlueprintCatalog(s);
    }
    Collect(L);
    boot.FinishRestore();
    Restored(s);
}
} // namespace Moho
