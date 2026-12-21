#include "AiBaseLua.h"
#include "AiBrainLuaInternal.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishResourceManager.h"
#include "AiSkirmishTypes.h"
#include "AniLuaInternal.h"
#include "LuaDiagnostic.h"
#include "LuaVectors.h"
#include "ScriptObjectCast.h"
#include "Unit.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
using ani_lua::Invoke;
AiSkirmishBase& Base(lua_State* L) {                                          // 0x924bc0
    return *RequireScriptObject<AiSkirmishBase>(L,1);
}

int GetPosition(lua_State* L) {                                              // 0x920200
    SCR_VectorObject(L,Base(L).mPosition).PushArgument(L);
    return 1;
}

int AddUnit(lua_State* L) {                                                   // 0x9203c0
    auto& base=Base(L);
    auto* unit=Unit::Require(L,2);
    base.UnitCompleted(*unit);
    return 0;
}

int UseBlueprint(lua_State* L) {                                             // 0x920580
    auto& base=Base(L);
    auto* name=ai_lua::String(L,2);
    gpg::LOG_Printf("*AI DEBUG: Using Skirmish Base Name = %s",name);
    base.ApplyTemplate(name,LuaArgument(L,3).ToBoolean());
    return 0;
}

int AddResourceType(lua_State* L) {                                          // 0x920cc0
    auto& base=Base(L);
    ESkirmishResourceType storage{};
    EEconResource resource{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&storage),ai_lua::String(L,2));
    LuaSetEnum(L,gpg::REF_MakeDynamic(&resource),ai_lua::String(L,3));
    float percent=LuaArgument(L,4).ToNumber();
    float cap=LuaArgument(L,5).ToNumber();
    if (storage!=ESKIRMISHRES_All) {
        if (!base.mResources) throw LuaRuntimeError("Skirmish base has no resource manager");
        base.mResources->AddType(storage,resource,percent,cap);
    }
    return 0;
}

const LuaBinding methods[]={
    {"GetPosition","base:GetPosition() - get the position",Invoke<GetPosition>},
    {"AddUnit","base:AddUnit(engineer) - Adds engineer to the base",Invoke<AddUnit>},
    {"UseSkirmishBaseBlueprint","base:UseSkirmishBaseBlueprint(blueprintName, useStartupItem)",
        Invoke<UseBlueprint>},
    {"AddResourceManagerType",
        "base:AddResourceManagerType(storageType, resourceType, percent, cap) - Adds a resource type to be monitored by base",
        Invoke<AddResourceType>},
};
} // namespace

AiBaseLuaBindings::AiBaseLuaBindings(LuaInitGroups& groups)
    : mClass(groups.sim,"moho.skirmish_base_manager_methods",SkirmishBaseMethods(),"AiSkirmishBase") {
    Unit::RegisterReflection();
    UNIT_RegisterAiLinks();
    ECON_RegisterReflection();
    SKIRMISH_RegisterEnums();
    for (auto& fn:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"AiSkirmishBase",&SkirmishBaseMethods()));
}
} // namespace Moho
