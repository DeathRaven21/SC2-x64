#include "SimResume.h"
#include "ArchiveFields.h"
#include "Entity.h"
#include "EntityDB.h"
#include "EntityIntel.h"
#include "EntitySpatial.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "LuaVectors.h"
#include "SimArchive.h"
#include "SimBoot.h"
#include <stdexcept>

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};

LuaObject Imported(lua_State* L,const char* path,const char* name) {
    RestoreTop stack{L};
    auto module=LuaImport(L,path);
    if (!module.Push() || !lua_istable(L,-1)) throw LuaRuntimeError(path);
    return LuaRawField(LuaObject(L,-1),name);
}

bool Ended(lua_State* L) {                                                     // 0x881520
    RestoreTop stack{L};
    auto gate=Imported(L,"/lua/sim/cinematics.lua","IsOpEnded");
    if (!gate.Push()) throw LuaRuntimeError("missing IsOpEnded");
    if (LuaCallback(L,0,1,"IsOpEnded")) {
        auto* reason=lua_tostring(L,-1);
        throw LuaRuntimeError(reason ? reason:"IsOpEnded failed");
    }
    return lua_toboolean(L,-1)!=0;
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
    auto sync=Imported(L,"/lua/SimSync.lua","SyncPlayableRect");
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
    if (Ended(sim.mLua)) return false;
    archive_fields::Field(a,sim);
    a.Reset(false);
    return true;
}

void SIM_LoadGameRecord(gpg::ReadArchive& a,SimBoot& boot) {
    auto& s=boot.State();
    auto* L=s.mLua;
    if (!L) throw std::logic_error("load requires a simulation VM");
    Collect(L);
    {
        Pause pause(L);
        archive_fields::Field(a,s);
        a.Reset(false);
    }
    Collect(L);
    boot.FinishRestore();
    Restored(s);
}
} // namespace Moho
