#include "ScenarioLua.h"
#include "AiMarker.h"
#include "AniLuaInternal.h"
#include "ArmyImpl.h"
#include "CAiBrain.h"
#include "LuaVectors.h"
#include "GameRules.h"
#include "ResourceId.h"
#include "UnitBlueprint.h"
#include "RotationMath.h"
#include "Sim.h"
#include "SimConsole.h"
#include "gpg/Time.h"
#include "SimArmy.h"
#include "SimLuaContext.h"
#include "STIMap.h"
#include "SimBoot.h"
#include "AiSkirmishGlobalUtility.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

int ListArmies(lua_State* L) {                                                // 0x81e3d0
    auto& armies=RequireLuaSimulation(L).mArmies;
    lua_createtable(L,int(armies.size()),0);
    for (unsigned i=0;i<armies.size();++i) {
        if (!armies[i]) continue;
        lua_pushstring(L,armies[i]->mConstant.mArmyName.c_str());
        lua_rawseti(L,-2,int(i+1));
    }
    return 1;
}

int GetArmyBrain(lua_State* L) {                                              // 0x81e560
    auto* army=FindLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    if (!army || !army->GetBrain()) return 0;
    return army->GetBrain()->Table().PushArgument(L).IsPresent() ? 1 : 0;
}

CArmyImpl& Army(lua_State* L) {
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    auto* impl=dynamic_cast<CArmyImpl*>(&army);
    if (!impl) throw LuaRuntimeError("Expected a simulation army");
    return *impl;
}

int SetArmyStart(lua_State* L) {                                              // 0x81e6e0
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    army.SetStartPosition({LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber()});
    return 0;
}

int GenerateArmyStart(lua_State* L) {                                         // 0x81e820
    Army(L).PickStartPosition();
    return 0;
}

int SetArmyPlans(lua_State* L) {                                              // 0x81e8e0
    auto* plans=LuaArgument(L,2).ToString();
    Army(L).SetCreateArgument(plans ? plans:"");
    return 0;
}

int InitializeArmyAI(lua_State* L) {                                          // 0x81ea40
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    if (!army.GetBrain()) throw LuaRuntimeError("Army has no AI brain");
    army.GetBrain()->OnCreate();
    return 0;
}

int ArmyInitializePrebuiltUnits(lua_State* L) {                               // 0x81eb10
    auto& army=RequireLuaArmy(RequireLuaSimulation(L),LuaArgument(L,1));
    if (!army.GetBrain()) throw LuaRuntimeError("Army has no AI brain");
    army.GetBrain()->OnSpawnPreBuiltUnits();
    return 0;
}

AiMarkerUtility& Markers(lua_State* L) {
    auto* graphs=RequireLuaSimulation(L).mGraphs;
    if (!graphs) throw LuaRuntimeError("Simulation has no scenario markers");
    return *graphs;
}

const char* Text(lua_State* L,int index) {
    const char* text=LuaArgument(L,index).ToString();
    if (!text) throw LuaRuntimeError("Expected a marker string");
    return text;
}

int Random(lua_State* L) {                                                   // 0x8932a0
    auto* rng=RequireLuaSimulation(L).mRandom;
    if (!rng) throw LuaRuntimeError("No simulation random stream");
    int argc=lua_gettop(L);
    if (!argc) lua_pushnumber(L,float(rng->mTwister.Unit()));
    else if (argc<=2) {
        int low=argc==1 ? 1:LuaArgument(L,1).ToInteger();
        int high=LuaArgument(L,argc).ToInteger();
        // Inclusive signed endpoints. The original forms the width with
        // wrapping unsigned arithmetic, even for reversed endpoints.
        unsigned value=rng->mTwister.Integer(unsigned(low),unsigned(high)+1);
        lua_pushnumber(L,float(int(value)));
    }
    // Too many arguments returns the top argument and consumes no word.
    return 1;
}

int AddMarker(lua_State* L) {                                                 // 0x895e60
    auto& markers=Markers(L);
    auto* name=Text(L,3);
    auto point=SCR_ReadVector3(LuaObject(L,2));
    markers.Add(Text(L,1),point,name);
    return 0;
}

int GetClosestMarker(lua_State* L) {                                          // 0x895ff0
    auto& markers=Markers(L);
    auto point=SCR_ReadVector3(LuaObject(L,2));
    auto nearest=markers.Nearest(Text(L,1),point);
    SCR_VectorObject(L,nearest).PushArgument(L);
    return 1;
}

int SelectedUnit(lua_State* L) {                                             // 0x893610
    lua_getglobal(L,"__selected_unit");
    return 1;
}

int SimConExecute(lua_State* L) {                                            // 0x893690, 0x893740
    auto* sim=FindLuaSimulation(L);
    if (!sim || SIM_CheckCheats(*sim))
        Console::Get().Execute(LuaArgument(L,1).ToString());
    return 0;
}

int GenerateRandomOrientation(lua_State* L) {                                // 0x894820
    auto* rng=RequireLuaSimulation(L).mRandom;
    if (!rng) throw LuaRuntimeError("No simulation random stream");
    // The stream is consumed in Lua x,y,z,w order before normalization.
    draw::Rotation q;
    q.x=float(rng->Gaussian());
    q.y=float(rng->Gaussian());
    q.z=float(rng->Gaussian());
    q.w=float(rng->Gaussian());
    draw::Normalize(q);
    SCR_VectorObject(L,q).PushArgument(L);
    return 1;
}

int GetGameTick(lua_State* L) {                                              // 0x8949e0, 0x894a90
    lua_pushnumber(L,float(unsigned(RequireLuaSimulation(L).mTick)));
    return 1;
}

int GetSystemTimeSecondsOnlyForProfileUse(lua_State* L) {                    // 0x894b40
    gpg::time::Timer timer{*gpg::time::GetStartTicks()};
    lua_pushnumber(L,float(timer.ElapsedSeconds()));
    return 1;
}

int GetGameTimeSeconds(lua_State* L) {                                        // 0x894960
    auto* sim=FindLuaSimulation(L);
    // The engine multiplies the unsigned tick by a single-precision constant
    // before rounding the result to the single-precision Lua number.
    unsigned tick=sim ? unsigned(sim->mTick) : 0;
    lua_pushnumber(L,float(double(tick)*double(0.1f)));
    return 1;
}

SimBoot& Session(lua_State* L) {
    auto* owner=SIM_OwnerFromLua(L);
    if (!owner || &owner->State()!=&RequireLuaSimulation(L))
        throw LuaRuntimeError("No simulation session");
    return *owner;
}

// ArchetypeEvaluator can run before the first strategic manager. Create
// the shared utility at the first setter and let the manager activate it.
template<bool land> int SetSkirmishMap(lua_State* L) {                         // 0x8961f0, 0x896300
    auto& utility=Session(L).EnsureSkirmish();
    (land?utility.mLandMap:utility.mAmphibiousMap)=LuaArgument(L,1).ToBoolean();
    return 0;
}

int SetSkirmishResearchNotRequired(lua_State* L) {                             // 0x896410
    Session(L).EnsureSkirmish().mResearchRequired=false;
    return 0;
}

int SetPlayableRect(lua_State* L) {                                           // 0x896f90
    auto* map=Session(L).SessionMap();
    if (!map) throw LuaRuntimeError("No simulation map");
    map->SetPlayableArea({LuaArgument(L,1).ToInteger(),LuaArgument(L,2).ToInteger(),
                          LuaArgument(L,3).ToInteger(),LuaArgument(L,4).ToInteger()});
    return 0;
}

int GetUnitBlueprintByName(lua_State* L) {                                   // 0x8972f0
    auto* rules=RequireLuaSimulation(L).mRules;
    auto* id=LuaArgument(L,1).ToString();
    auto* bp=rules && id ? rules->FindUnit(RResId(id)):nullptr;
    if (!bp || !bp->GetLuaObject(L).PushArgument(L).IsPresent()) lua_pushnil(L);
    return 1;
}

int GetFocusArmy(lua_State* L) {                                              // 0x897410
    auto index=RequireLuaSimulation(L).mFocusArmy;
    lua_pushnumber(L,index==~0u ? -1.f : float(int(index+1)));
    return 1;
}

const LuaBinding globals[]={
    {"ListArmies","",Invoke<ListArmies>},
    {"GetArmyBrain","army",Invoke<GetArmyBrain>},
    {"SetArmyStart","army, x, z",Invoke<SetArmyStart>},
    {"GenerateArmyStart","army",Invoke<GenerateArmyStart>},
    {"SetArmyPlans","army, plans",Invoke<SetArmyPlans>},
    {"InitializeArmyAI","army",Invoke<InitializeArmyAI>},
    {"ArmyInitializePrebuiltUnits","army",Invoke<ArmyInitializePrebuiltUnits>},
    {"Random","Random([[min,] max])",Invoke<Random>},
    {"SelectedUnit",
        "unit = SelectedUnit() -- Returns the currently selected unit. For use at the lua console, so you can call Lua methods on a unit.",
        Invoke<SelectedUnit>},
    {"SimConExecute","SimConExecute('command string') -- Perform a console command",Invoke<SimConExecute>},
    {"GenerateRandomOrientation","rotation = GenerateRandomOrientation()",Invoke<GenerateRandomOrientation>},
    {"GetGameTimeSeconds",
        "Get the current game time in seconds. The game time is the simulation time, that stops when the game is paused.",
        Invoke<GetGameTimeSeconds>},
    {"GetGameTick",
        "Get the current game time in ticks. The game time is the simulation time, that stops when the game is paused.",
        Invoke<GetGameTick>},
    {"GetSystemTimeSecondsOnlyForProfileUse",
        "float GetSystemTimeSecondsOnlyForProfileUse() - returns System time in seconds",
        Invoke<GetSystemTimeSecondsOnlyForProfileUse>},
    {"AddMarker","AddMarker(type, position)",Invoke<AddMarker>},
    {"GetClosestMarker","GetClosestMarker(type, position)",Invoke<GetClosestMarker>},
    {"SetSkirmishLandMap","SetSkirmishLandMap(bool)",Invoke<SetSkirmishMap<true>>},
    {"SetSkirmishAmphibiousMap","SetSkirmishAmphibiousMap(bool)",Invoke<SetSkirmishMap<false>>},
    // The original entry at 0x8963b0 reuses the preceding method's name as its help.
    {"SetSkirmishResearchNotRequired","SetSkirmishAmphibiousMap",Invoke<SetSkirmishResearchNotRequired>},
    {"SetPlayableRect","SetPlayableRect( minX, minZ, maxX, maxZ )",Invoke<SetPlayableRect>},
    {"GetUnitBlueprintByName","blueprint = GetUnitBlueprintByName(bpName)",Invoke<GetUnitBlueprintByName>},
    {"GetFocusArmy","GetFocusArmy()",Invoke<GetFocusArmy>},
};
} // namespace

ScenarioLuaBindings::ScenarioLuaBindings(LuaInitGroups& groups,Sim* sim) {
    MARKER_RegisterReflection();
    for (auto& fn:globals)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,fn,"<global>",nullptr,sim));
}
} // namespace Moho
