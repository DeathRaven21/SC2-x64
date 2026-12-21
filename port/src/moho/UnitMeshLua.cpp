#include "UnitMeshLua.h"
#include "AniLuaInternal.h"
#include "BatchFactory.h"
#include "EntityClass.h"
#include "EntityDisplay.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "MeshBlueprint.h"
#include "ResourceManager.h"
#include "ScmFactory.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitLifecycle.h"

namespace Moho {
namespace {
int SetStrategicUnderlay(lua_State* L) {                                      // 0x7c39d0
    auto* unit=Unit::Require(L,1);
    const char* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("Expected a strategic underlay icon");
    SetEntityStrategicUnderlay(*unit,RResId(name),static_cast<ResourceFactoryHost*>(LuaBindingContext(L)));
    return 0;
}

void PrefetchLOD(Unit& unit,const RMeshBlueprintLOD& lod,ResourceFactoryHost& host) { // 0x7a1630
    if (lod.mMeshName.empty()) return;
    auto& handles=unit.EnsureLifecycle().mMeshes.mHandles;
    handles.push_back({host.Request(lod.mMeshName.c_str(),gpg::RTYPE_Of<RScmResource>())});
}

int PrefetchMeshes(lua_State* L) {                                           // 0x7d7d30
    auto* unit=Unit::Require(L,1);
    if (!lua_istable(L,2)) return 0;
    auto* host=static_cast<ResourceFactoryHost*>(LuaBindingContext(L));
    auto* rules=unit->mSim ? unit->mSim->mRules:nullptr;
    if (!rules) throw LuaRuntimeError("PrefetchMeshes requires simulation rules");
    // The Lua table contains blueprint identifiers. Each invocation appends
    // every nonempty LOD to the unit's own list, including duplicate requests.
    for (LuaTableIterator it(LuaObject(L,2));it;++it) {
        if (it.Value().Type()!=LUA_TSTRING) continue;
        const char* name=it.Value().PushArgument(L).ToString();
        RResId id(name);
        lua_pop(L,1);
        if (auto* mesh=rules->FindMesh(id))
            for (auto& lod:mesh->mLODs) PrefetchLOD(*unit,lod,host ? *host:ResourceManager::Get());
    }
    return 0;
}

const LuaBinding underlay{"SetStrategicUnderlay","SetStrategicUnderlay(icon)", // 0x7c3970
                          ani_lua::Invoke<SetStrategicUnderlay>};
const LuaBinding prefetch{"PrefetchMeshes","PrefetchMeshes() - prefetches meshes for future use",
                          ani_lua::Invoke<PrefetchMeshes>};
} // namespace

UnitMeshLuaBindings::UnitMeshLuaBindings(LuaInitGroups& groups,ResourceFactoryHost* host)
    :mUnderlay(groups.sim,underlay,"Unit",&UnitMethods(),host),
     mPrefetch(groups.sim,prefetch,"Unit",&UnitMethods(),host) {
    BATCHTEXTURE_RegisterReflection();
    Unit::RegisterReflection();
    SCM_RegisterReflection();
}
} // namespace Moho
