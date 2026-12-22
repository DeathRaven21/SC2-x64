#include "SimArchive.h"
#include "AiConstructionUtility.h"
#include "AiGlobalArchive.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiMarker.h"
#include "AimManipulatorReflect.h"
#include "ArmyImpl.h"
#include "BuildOccupancy.h"
#include "BuildTaskReflect.h"
#include "CommandActionReflect.h"
#include "CommandAttackArchive.h"
#include "CommandCostume.h"
#include "CommandDB.h"
#include "CommandDBReflect.h"
#include "CommandGroupSync.h"
#include "CommandGuard.h"
#include "CommandJump.h"
#include "CommandMoveReflect.h"
#include "CommandPatrol.h"
#include "CommandPod.h"
#include "CommandReflect.h"
#include "CommandRefuel.h"
#include "CommandScript.h"
#include "CommandTransportReflect.h"
#include "DecalBufferArchive.h"
#include "EffectBeamArchive.h"
#include "EffectEmitterArchive.h"
#include "EffectTrailArchive.h"
#include "EntityDB.h"
#include "EntityDBArchive.h"
#include "GameRulesImpl.h"
#include "IntelReflect.h"
#include "KoreReflection.h"
#include "LuaCallObserver.h"
#include "OccupancyArchive.h"
#include "PhysConstantsReflect.h"
#include "PrefetchReflect.h"
#include "ResearchArchive.h"
#include "ResearchDB.h"
#include "ScrDiskWatcher.h"
#include "ScriptObject.h"
#include "ShieldListArchive.h"
#include "SimArmyArchive.h"
#include "SimBoot.h"
#include "SimConsoleArchive.h"
#include "SimDirtyArchive.h"
#include "SimLuaArchive.h"
#include "SimMapArchive.h"
#include "SimOwnerArchive.h"
#include "SimReflect.h"
#include "SimResources.h"
#include "SimulationControl.h"
#include "StatReflect.h"
#include "gpg/RScopedPointerType.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;

// The registration order fixes the indices used by every nested pointer.
// The Lua wrapper follows the Sim, and all four stage addresses are bound
// even in version one, where only the first three stages have fields.
template<class A,class T>
void Root(A& a,T* value) {
    auto ref=REF_MakeDynamic(value);
    if constexpr (std::is_same_v<A,ReadArchive>) a.PreRegister(ref);
    else a.PreRegisterOwned(ref);
}

template<class A>
void Bind(A& a,Sim& s) {
    auto* footprints=s.mRules ? s.mRules->Footprints():nullptr;
    if (!footprints || !s.mMap || !s.mOccupancy)
        throw std::logic_error("simulation archive requires the launch map and rules");
    Root(a,s.mRules);
    Root(a,const_cast<SRuleFootprintsBlueprint*>(footprints));
    Root(a,const_cast<STIMap*>(s.mMap));
    Root(a,&s.mStage958);
    Root(a,&s.mStage96C);
    Root(a,&s.mTaskStage);
    Root(a,&s.mStage994);

    auto* L=s.mLua;
    const int top=lua_gettop(L);
    lua_pushliteral(L,"ResetSyncTable");
    lua_rawget(L,LUA_GLOBALSINDEX);
    LuaCallback(L,0,0,"ResetSyncTable");
    lua_settop(L,top);
}

template<class A>
void Tasks(A& a,Sim& s,int version) {
    archive_fields::Field(a,s.mStage958);
    archive_fields::Field(a,s.mStage96C);
    archive_fields::Field(a,s.mTaskStage);
    if (version>=2) archive_fields::Field(a,s.mStage994);
}

void Load(ReadArchive* a,void* object,int version,RRef*) {                    // 0x877650
    auto& s=*static_cast<Sim*>(object);
    auto* owner=SIM_OwnerFromLua(s.mLua);
    if (!owner || &owner->State()!=&s)
        throw std::logic_error("simulation archive requires an initialized map owner");
    owner->ReadFields(*a,version);
}

void Save(WriteArchive* a,void* object,int version,RRef*) {                   // 0x877670
    WriteSimFields(*a,*static_cast<Sim*>(object),version);
}
} // namespace

void SimBoot::ReadFields(gpg::ReadArchive& a,int version) {
    auto& s=mSim;
    if (!mSession || !s.mLua || !mMap || s.mMap!=mMap.get())
        throw std::logic_error("simulation archive requires a prepared map owner");
    Root(a,&s);
    Kore::LuaArchive session(a,s.mLua);
    Bind(a,s);
    ReadMapAreas(a);
    unsigned tick;
    a.ReadUInt(&tick);
    s.mTick=static_cast<int>(tick);
    ReadServices(a);
    a.ReadUInt(&s.mCommandSequence);
    ReadDecals(a);
    ReadEffects(a);
    Tasks(a,s,version);
    ReadSimConsole(a,s);
    ReadShields(a,s);
    ReadDirtyEntities(a,s);
    a.ReadBool(&s.mConsole.mCheatsEnabled);
    a.ReadBool(&s.mStopped);
    if (version>=2) ReadUtilities(a);
    ReadEntities(a,version);
    ReadScriptPairs(a,SimGlobals(s.mLua));
}

void WriteSimFields(gpg::WriteArchive& a,Sim& s,int version) {
    if (!s.mLua) throw std::logic_error("simulation archive requires a Lua VM");
    Root(a,&s);
    Kore::LuaArchive session(a,s.mLua);
    Bind(a,s);
    WriteMapAreas(a,*s.mMap,SIM_Control(s));
    a.WriteUInt(unsigned(s.mTick));
    sim_archive::WriteOwned(a,s.mRandom);
    gpg::RRef owner{};
    WritePhysConstants(a,s.mPhysConstants,&owner);
    archive_fields::Field(a,*const_cast<BuildOccupancy*>(s.mOccupancy));
    sim_archive::WriteResources(a,s.mResources);
    WriteSimArmies(a,s);
    sim_archive::WriteOwned(a,s.mCommandManager);
    sim_archive::WriteOwned(a,s.mResearchCommands);
    a.WriteUInt(s.mCommandSequence);
    WriteSimDecals(a,s);
    WriteSimEffects(a,s);
    Tasks(a,s,version);
    WriteSimConsole(a,s);
    WriteShields(a,s);
    WriteDirtyEntities(a,s);
    a.WriteBool(s.mConsole.mCheatsEnabled);
    a.WriteBool(s.mStopped);
    if (version>=2) WriteSimUtilities(a,s);
    sim_archive::WriteOwned(a,s.mEntities);
    WriteScriptPairs(a,SimGlobals(s.mLua));
}

void SIM_RegisterArchive() {
    SIM_RegisterReflection();
    RULES_RegisterReflection();
    INTELGRID_RegisterReflection();
    TASK_RegisterReflection();
    RANDOM_RegisterReflection();
    PHYS_RegisterReflection();
    OCCUPANCY_RegisterArchive();
    SIMRESOURCES_RegisterReflection();
    CArmyImpl::RegisterArchive();
    COMMANDDB_RegisterReflection();
    RESEARCH_RegisterArchive();
    DECAL_RegisterBufferArchive();
    EFFECT_RegisterBeamArchive();
    EFFECT_RegisterTrailArchive();
    EFFECT_RegisterEmitterArchive();
    SHIELD_RegisterListArchive();
    SKIRMISH_RegisterGlobalArchive();
    AiConstructionUtility::RegisterArchive();
    AiMarkerUtility::RegisterArchive();
    gpg::RTYPE_RegisterScopedPointer<AiSkirmishGlobalUtility>(                // 0x887430
        ".?AV?$scoped_ptr@VAiSkirmishGlobalUtility@Moho@@@boost@@");
    gpg::RTYPE_RegisterScopedPointer<AiConstructionUtility>(                  // 0x8874a0
        ".?AV?$scoped_ptr@VAiConstructionUtility@Moho@@@boost@@");
    gpg::RTYPE_RegisterScopedPointer<AiMarkerUtility>(                        // 0x887510
        ".?AV?$scoped_ptr@VAiMarkerUtility@Moho@@@boost@@");
    ENTITYDB_RegisterArchive();
    AIM_RegisterReflection();
    COMMAND_RegisterReflection();
    COMMAND_RegisterConstructionTasks();
    COMMAND_RegisterActionTasks();
    COMMAND_RegisterAttackTasks();
    COMMAND_RegisterTransportTasks();
    COMMAND_RegisterMoveTasks();
    COMMAND_RegisterGuardTasks();
    COMMAND_RegisterGroupSyncTask();
    COMMAND_RegisterPatrolTask();
    COMMAND_RegisterPodTasks();
    COMMAND_RegisterRefuelTask();
    COMMAND_RegisterScriptTask();
    COMMAND_RegisterJumpTask();
    COMMAND_RegisterCostumeTask();
    ScrDiskWatcherTask::RegisterReflection();
    RegisterPrefetchReflection();
    // These first appear by name in userdata and army archives. In a fresh
    // process neither a script holder nor a live stats tree has been created.
    CScriptObject::RegisterReflection();
    gpg::RPointerType<CScriptObject>::Get();
    STATS_RegisterReflection();
    gpg::RTYPE_Of<Stats<StatItem>>();
    static gpg::SerSaveLoadHelper<Sim> fields(Load,Save);                        // 0x107fe10
}
} // namespace Moho
