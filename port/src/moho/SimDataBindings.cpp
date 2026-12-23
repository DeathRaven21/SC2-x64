#include "SimDataBindings.h"
#include "LoadingScreenLua.h"
#include "MoviePlayback.h"
#include "MovieSystem.h"
#include "ArmyDebugCommands.h"
#include "SimOrderLua.h"
#include "AiBaseLua.h"
#include "AiNavigatorLua.h"
#include "AiAttackerLua.h"
#include "AiTargetLua.h"
#include "AiPersonalityLua.h"
#include "AimLua.h"
#include "AniLua.h"
#include "AnimatorLua.h"
#include "BoneEntityManipulator.h"
#include "CollisionManipulator.h"
#include "CommandScript.h"
#include "Damage.h"
#include "DamageActions.h"
#include "EconomyEventLua.h"
#include "EffectLua.h"
#include "FootPlantManipulator.h"
#include "MotorLua.h"
#include "ShieldLua.h"
#include "RotateManipulator.h"
#include "SlaveManipulator.h"
#include "SlideManipulator.h"
#include "StorageManipulator.h"
#include "ThrustManipulator.h"
#include "TurnManipulator.h"
#include "ArmyImpl.h"
#include "ArmySetupLua.h"
#include "ArmyStatusLua.h"
#include "SkirmishSetupLua.h"
#include "PlatoonQueryLua.h"
#include "PlatoonSquadLua.h"
#include "PlatoonFormationLua.h"
#include "PlatoonPriorityLua.h"
#include "PlatoonTargetLua.h"
#include "PlatoonActionLua.h"
#include "PlatoonOrderLua.h"
#include "CategoryLua.h"
#include "AniLuaInternal.h"
#include "Entity.h"
#include "GameRules.h"
#include "GameLightFxLua.h"
#include "SimLuaContext.h"
#include "SimulationControl.h"
#include "../gpg/FloatMath.h"
#include "CommandLine.h"
#include "EntityAttachLua.h"
#include "EntityAnimationLua.h"
#include "EntityAppearanceLua.h"
#include "UnitMeshLua.h"
#include "EntityClass.h"
#include "EntityGeometryLua.h"
#include "EntityTransformLua.h"
#include "EntityForceLua.h"
#include "EntityMeshLua.h"
#include "EntityStatusLua.h"
#include "EntityIdentityLua.h"
#include "EntityLifeLua.h"
#include "EntityLua.h"
#include "EntityMarkerLua.h"
#include "EntityQueryLua.h"
#include "EntitySensorLua.h"
#include "EntityStateLua.h"
#include "EntityTextureLua.h"
#include "LanguageSettings.h"
#include "Localization.h"
#include "LightLua.h"
#include "LuaGameLibraries.h"
#include "LuaOrientation.h"
#include "LuaSimLibraries.h"
#include "LuaVectorMath.h"
#include "LuaVectors.h"
#include "MapObjectLua.h"
#include "PrefetchSet.h"
#include "ProjectileLua.h"
#include "PropLua.h"
#include "ReclaimLua.h"
#include "ReconBlipLua.h"
#include "ResourceManager.h"
#include "ScenarioLua.h"
#include "SimCoreLua.h"
#include "SimSpatialLua.h"
#include "TerrainLua.h"
#include "UnitEconomyLua.h"
#include "UnitAnimationLua.h"
#include "UnitBuffLua.h"
#include "UnitCombatLua.h"
#include "UnitLabelLua.h"
#include "UnitStateLua.h"
#include "UnitActivityLua.h"
#include "UnitMovementLua.h"
#include "UnitNavigationLua.h"
#include "UnitAttributeLua.h"
#include "UnitCapabilityLua.h"
#include "UnitTransferLua.h"
#include "UnitUpgradeLua.h"
#include "UnitTransportLua.h"
#include "UnitLinksLua.h"
#include "UnitMeleeLua.h"
#include "UnitQueueLua.h"
#include "UnitSiloLua.h"
#include "UnitSupplyLua.h"
#include "UnitTargetLua.h"
#include "UnitCostumeLua.h"
#include "UnitSpawnLua.h"
#include "WeaponLua.h"
#include "CollisionBeamLua.h"
#include "WarpLua.h"

namespace Moho {
namespace {
int ParseEntityCategory(lua_State* L) {                                       // 0x893a90
    auto& sim=RequireLuaSimulation(L);
    auto* text=lua_tostring(L,1);
    if (!text || !sim.mRules) throw LuaRuntimeError("Expected an entity category expression");
    auto result=MakeLuaCategory(L,sim.mRules->ParseCategory(text));
    if (!result.PushArgument(L).IsPresent()) throw LuaRuntimeError("cannot push EntityCategory");
    return 1;
}

int ShakeCamera(lua_State* L) {                                               // 0x773420
    auto position=Entity::Require(L,1)->mVariable.mTransform28.position;
    auto read=[&](int i) { return gpg::LoadX87(LuaArgument(L,i).ToNumber()); };
    CameraShake event{{gpg::LoadX87(position.x),gpg::LoadX87(position.y),gpg::LoadX87(position.z)},
                      read(2),read(3),read(4),read(5)};
    SIM_Control(RequireLuaSimulation(L)).mCameraShakes.push_back(event);
    return 0;
}

const LuaBinding parse{"ParseEntityCategory","parse a string to generate a new entity category",
                       ani_lua::Invoke<ParseEntityCategory>};
const LuaBinding shake{"ShakeCamera",R"(Entity:ShakeCamera(radius, max, min, duration)
Shake the camera. This is a method of entities rather than a global function
because it takes the position of the entity as the epicenter where it shakes more.

    radius - distance from epicenter at which shaking falls off to 'min'
    max - size of shaking in world units, when looking at epicenter
    min - size of shaking in world units, when at 'radius' distance or farther
    duration - length of time to shake for, in seconds)",ani_lua::Invoke<ShakeCamera>};
} // namespace

SimDataForms::SimDataForms(LuaInitGroups& groups,Sim* sim)
    :mParse(groups.sim,parse,"<global>",nullptr,sim),
     mShake(groups.sim,shake,"Entity",&EntityMethods(),sim) {
    Entity::RegisterReflection();
    ENTITYCATEGORY_RegisterReflection();
}

void RegisterSimDataBindings(lua_State* L,SimScriptHost* host) {
    static SimScriptHost defaults;
    if (!host) host=&defaults;
    SIM_SetDebugLuaHost(L,host);
    auto* resources=host->resources;
    CArmyImpl::RegisterReflection();
    RegisterGameDataBindings(L);
    RegisterSimLibraries(L);
    GameLightFxBindings::RegisterSim(L);
    host->arguments.Register(L);
    LOC_RegisterLua(L);
    RegisterUILanguage(L);
    RegisterSimLanguage(L);
    RegisterLuaVectors(L);
    RegisterLuaVectorMath(L);
    RegisterLuaOrientation(L);
    RegisterPrefetchBindings(L,resources ? *resources : ResourceManager::Get());

    LuaInitGroups groups;
    CategoryLuaBindings categories(groups);
    SimDataForms data(groups);
    LoadingTransitionBinding loading(groups);
    MovieFinishedBinding movies(groups);
    MovieDurationBinding duration(groups);
    ReconBlipBindings blips(groups);
    EntityLuaBindings entities(groups);
    EntityAttachLuaBindings attach(groups);
    EntityAnimationLuaBindings userAnimation(groups,resources);
    EntityAppearanceBindings appearance(groups);
    UnitMeshLuaBindings unitMeshes(groups,resources);
    EntityIdentityBindings identity(groups);
    EntityLifeBindings life(groups);
    EntityMarkerBindings markers(groups);
    EntityQueryBindings queries(groups);
    EntityGeometryBindings geometry(groups);
    EntityTransformBindings transforms(groups);
    EntityForceBindings forces(groups);
    EntityMeshBindings mesh(groups);
    EntityStatusBindings entityStatus(groups);
    EntityStateBindings state(groups);
    EntityTextureLuaBindings texture(groups);
    EntitySubclassBindings subclasses(groups);
    EntitySensorBindings sensors(groups);
    ShieldLuaBindings shields(groups);
    PropLuaBindings props(groups);
    AniLuaBindings manipulator(groups);
    RotateLuaBindings rotators(groups);
    SlaveLuaBindings slaves(groups);
    SlideLuaBindings sliders(groups);
    StorageLuaBindings storage(groups);
    ThrustLuaBindings thrusts(groups);
    TurnLuaBindings turns(groups);
    AnimatorLuaBindings animator(groups,resources);
    AimLuaBindings aiming(groups);
    BoneEntityLuaBindings bones(groups);
    CollisionLuaBindings collision(groups);
    FootPlantLuaBindings feet(groups);
    MotorLuaBindings motors(groups);
    ScriptTaskLuaBindings tasks(groups);
    DamageLuaBindings damage(groups);
    DamageActionBindings actions(groups);
    EconomyEventLuaBindings events(groups);
    EffectLuaBindings effects(groups);
    LightLuaBindings lights(groups);
    ProjectileLuaBindings projectiles(groups);
    ReclaimLuaBindings reclaim(groups);
    UnitEconomyBindings economy(groups);
    UnitAnimationLuaBindings animations(groups);
    UnitManipulatorBindings manipulators(groups);
    UnitBuffLuaBindings buffs(groups);
    UnitCombatBindings unitCombat(groups);
    UnitLabelBindings labels(groups);
    UnitStateBindings unitStates(groups);
    UnitActivityBindings unitActivity(groups);
    StunAreaBinding stunArea(groups);
    UnitMovementBindings movement(groups);
    UnitNavigationBindings unitNavigation(groups);
    UnitAttributeBindings attributes(groups);
    UnitCapabilityBindings capabilities(groups);
    UnitTransferBindings transfers(groups);
    UnitUpgradeBindings upgrades(groups);
    UnitTransportBindings transport(groups);
    UnitLinksBindings unitLinks(groups);
    UnitMeleeBindings unitMelee(groups);
    UnitQueueBindings unitQueue(groups);
    UnitSiloBindings unitSilo(groups);
    UnitSupplyBindings unitSupply(groups);
    UnitTargetBindings unitTarget(groups);
    UnitCostumeBindings unitCostume(groups,resources);
    UnitSpawnLuaBindings spawn(groups);
    UnitWeaponLuaBindings weapons(groups);
    CollisionBeamBindings beams(groups);
    WarpLuaBindings warp(groups);
    AiPersonalityLuaBindings personalities(groups);
    AiBrainLuaBindings brains(groups,*host);
    AiBaseLuaBindings bases(groups);
    AiNavigatorLuaBindings navigation(groups);
    AiAttackerLuaBindings attackers(groups);
    AiTargetLuaBindings targets(groups);
    ArmySetupLuaBindings armies(groups,&host->arguments);
    ArmyStatusLuaBindings status(groups);
    SkirmishSetupLuaBindings skirmish(groups);
    PlatoonQueryLuaBindings platoonQueries(groups);
    PlatoonSquadLuaBindings platoonSquads(groups);
    PlatoonFormationLuaBindings platoonFormations(groups);
    PlatoonPriorityLuaBindings platoonPriorities(groups);
    PlatoonTargetLuaBindings platoonTargets(groups);
    PlatoonActionLuaBindings platoonActions(groups);
    PlatoonOrderLuaBindings platoonOrders(groups);
    SimCoreLuaBindings simulation(groups);
    SimSpatialLuaBindings spatial(groups);
    ScenarioLuaBindings scenario(groups);
    SimOrderLuaBindings orders(groups);
    TerrainLuaBindings terrain(groups);
    MapObjectLuaBindings objects(groups);
    groups.core.Apply(L);
    groups.sim.Apply(L);
}
} // namespace Moho
