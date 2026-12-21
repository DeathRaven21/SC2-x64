#include "UnitArchive.h"
#include "AiBuilder.h"
#include "AiBuilderReflect.h"
#include "AiNavigator.h"
#include "AiNavigatorReflect.h"
#include "AiSiloBuild.h"
#include "AiSkirmishTypes.h"
#include "AiTransport.h"
#include "AiTransportReflect.h"
#include "AniActorReflect.h"
#include "AnimationManipulator.h"
#include "ArchiveFields.h"
#include "AttackerArchive.h"
#include "AiAttacker.h"
#include "BuildOccupancy.h"
#include "CommandDispatch.h"
#include "CommandDispatchArchive.h"
#include "CommandGroups.h"
#include "CommandQueue.h"
#include "EconomyEventArchive.h"
#include "EntityArchive.h"
#include "EntitySet.h"
#include "EntitySpatial.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "RaisedPlatformIndex.h"
#include "SimEconomyArchive.h"
#include "SimReflect.h"
#include "STIUnitConstant.h"
#include "Unit.h"
#include "UnitAnimation.h"
#include "UnitBlueprint.h"
#include "UnitContainers.h"
#include "UnitCreate.h"
#include "UnitInitialization.h"
#include "UnitLifecycle.h"
#include "UnitMotion.h"
#include "UnitMotionArchive.h"
#include "UnitNavigation.h"
#include "UnitReferences.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void SaveArgs(WriteArchive* a,void* object,int,RRef*,SerSaveConstructResult* result) { // 0x7a18a0
    RRef owner{};
    WriteSim(*a,static_cast<Unit*>(object)->mSim,&owner);
    result->mState=kTrackUnowned;
}

void Construct(ReadArchive* a,int,RRef*,SerConstructResult* result) {          // 0x7a1a30, 0x7a1a50
    Sim* sim=nullptr;
    RRef owner{};
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("Unit archive requires a simulation");
    auto u=std::make_unique<Unit>(*sim,0x100);                                // 0x795480
    CountUnitInstance(*u);
    InitializeUnitConstants(u->mUnitConstant);
    u->mUnknown9B2=true;
    result->SetUnowned(REF_MakeDynamic(u.get()),0);
    u.release();
}

// A command host can lend its components to a live unit. On disk the
// unit owns them, and a new load uses the lifecycle's owning slots.
template<class T> void Component(ReadArchive& a,T*& slot,std::unique_ptr<T>& owner) {
    TransferOwned(a,owner);
    slot=owner.get();
}
template<class T> void Component(WriteArchive& a,T* slot,const std::unique_ptr<T>&) {
    RRef owner{};
    a.WritePointer(REF_MakeDynamic(slot),kTrackOwned,&owner);
}

std::string Text(const LuaObject& object) {
    auto* text=object.PushArgument().ToString();
    std::string result=text ? text : "";
    LuaPop(object.State(),1);
    return result;
}

// The animation player is a link into the restored actor. Bind the
// blueprint's base layer without replacing the player or its controls.
void RestoreAnimation(Unit& u,UnitAnimationState& state,RUnitBlueprint& bp) {
    auto* L=u.mSim->mLua;
    if (!L) throw std::logic_error("restoring an animation tree requires the simulation Lua state");
    auto set=LuaRawField(bp.GetLuaObject(L),"AnimSet");
    if (LuaIsNil(set)) return;
    state.map=std::make_unique<UnitAnimationMap>(&u);
    u.mAnimationMap=state.map.get();
    state.tree=std::make_unique<CAnimTree>();
    u.mUnitAnimation=state.tree.get();
    state.tree->Initialize(bp.mAnimTree,state.player.Get(),*state.map);
    for (LuaTableIterator it(set);it;++it) {
        auto name=Text(it.Key());
        if (it.Value().Type()==LUA_TSTRING) {
            if (!u.mSim->mRules) throw std::logic_error("missing animation lookup rules");
            state.map->Bind(name,Text(it.Value()),0,*u.mSim->mRules);
        }
    }
}

void PostLoad(Unit& u,UnitLifecycle& state) {                                  // 0x7aaaab..0x7aaf50
    RegisterUnitNavigation(u);
    state.mObstacleInstalled=false;
    if (state.mFootprintMarked) u.AddPathBlocker();
    auto* map=u.mSim->mOccupancy;
    if (!(SpatialArea::FromRect(u.mReservedArea)==SpatialArea::FromRect(Rect2i{}))) {
        if (!map || !map->reserved) throw std::logic_error("command area reservation grid unavailable");
        BuildOccupancy::Fill(*map->reserved,u.mReservedArea,true);
    }
    u.mUnknown9B2=true;
    if (u.mSpatial->collision) u.UpdateCollision();
    auto* bp=dynamic_cast<RUnitBlueprint*>(u.mConstant.mBlueprint);
    if (bp && !bp->mAnimTree.mAnimTreeStates.empty()) RestoreAnimation(u,*state.mAnimation,*bp);
    if (u.mNavigationAgent && u.mCommandQueue) {
        auto* cmd=u.mCommandQueue->Front();
        if (cmd && cmd->mUnknown120) FormCommandGroups(u,*cmd);
    }
    if (auto* platforms=map ? map->platforms : nullptr) {
        if (bp && !u.HasUnitMotion() && !bp->mPhysics.mRaisedPlatforms.empty())
            state.mPlatform=platforms->Attach(u);
        else if (u.HasUnitMotion() && !u.mUnknown9AF) platforms->Refresh(u);
    }
}

template<class Archive>
void Fields(Archive* a,void* p,int version,RRef*) {                             // 0x7aa220, 0x7aafa0
    constexpr bool reading=std::is_same_v<Archive,ReadArchive>;
    auto& u=*static_cast<Unit*>(p);
    auto& s=u.EnsureLifecycle();
    Field<Entity>(*a,u);
    Field(*a,u.mUnitConstant);
    Field(*a,u.mUnitVariable);
    Component(*a,u.mUnitMotion,s.mUnitMotion);
    Component(*a,u.mCommandQueue,s.mCommandQueue);
    Component(*a,u.mAlternateQueue,s.mAlternateQueue);
    Component(*a,u.mCommandIL,s.mCommandIL);

    Field<WeakPtr<Unit>>(*a,u.mRelatedUnit);
    Field<WeakPtr<Unit>>(*a,u.mUnit77C);
    Field<WeakPtr<Unit>>(*a,u.mUnit784);
    Field<WeakPtr<Entity>>(*a,u.mBuildTarget);
    Field<WeakPtr<Entity>>(*a,u.mAttackTarget);
    Field<WeakPtr<Unit>>(*a,u.mGuardTarget);
    auto& guard=*u.mGuardState;
    Field(*a,guard.position);
    Field(*a,u.mGuards);
    TransferOwned(*a,u.mGuardFormation);

    Value(*a,u.mUnknown9B1);
    Value(*a,u.mLastBuildTick);
    auto& economy=u.mEconomy;
    TransferOwned(*a,economy.mStorage);
    Value(*a,s.mUnknown820);
    TransferOwned(*a,economy.mRequest);
    Value(*a,economy.mConsumptionActive);
    Value(*a,economy.mProductionActive);
    Value(*a,economy.mConsumptionFraction);
    TransferOwned(*a,u.mActor);
    Component(*a,u.mAttacker,s.mAttacker);
    Component(*a,u.mDispatch,s.mDispatch);
    Component(*a,u.mAlternateDispatch,s.mAlternateDispatch);
    Component(*a,u.mDispatchIL,s.mDispatchIL);
    Component(*a,u.mBuilder,s.mBuilder);
    Component(*a,u.mSiloBuild,s.mSiloBuild);
    Component(*a,u.mTransport,s.mTransport);
    Value(*a,s.mFootprintMarked);
    Value(*a,u.mTransportLoad);
    Field(*a,s.mArmor);
    UNIT_TransferEvents(*a,u);
    if constexpr (reading) a->ReadUChar(&u.mTerrainType);
    else a->WriteUChar(u.mTerrainType);
    Value(*a,s.mUnknown9AA);
    UNIT_TransferCache(*a,u);
    Field(*a,u.mReservedArea);
    Field<managed_fastvector<ScopedWeakPtr<Entity>>>(*a,guard.targets);
    if constexpr (reading) {
        unsigned tick;
        a->ReadUInt(&tick);
        guard.scanTick=static_cast<int>(tick);
    } else a->WriteUInt(static_cast<unsigned>(guard.scanTick));
    Value(*a,s.mEngineer);
    Value(*a,s.mNaval);
    Value(*a,u.mUnknown9AF);
    Value(*a,s.mGridBasedMotion);
    Value(*a,u.mCaptureRate);
    Field<fastvector<ReconBlip*>>(*a,s.mReconBlips);
    Value(*a,u.mUnknown9B3);
    if constexpr (reading)
        if (!s.mAnimation) s.mAnimation=std::make_unique<UnitAnimationState>();
    ScopedWeakPtr<CAnimationManipulator> empty;
    Field<WeakPtr<CAnimationManipulator>>(*a,s.mAnimation?s.mAnimation->player:empty);
    if (version>=2) UNIT_TransferAiLinks(*a,u);
    UNIT_TransferTrackedDamage(*a,u);
    if constexpr (reading) PostLoad(u,s);
    Component(*a,u.mNavigator,s.mNavigator);
}
} // namespace

void UNIT_RegisterArchive() {
    ENTITY_RegisterArchive();
    Unit::RegisterReflection();
    STI_RegisterUnitConstants();
    STI_RegisterUnitVariable();
    UNITMOTION_RegisterArchive();
    COMMAND_RegisterDispatchers();
    ENTITYSET_RegisterReflection();
    ECON_RegisterSimArchive();
    ANIACTOR_RegisterReflection();
    ATTACKER_RegisterReflection();
    BUILDER_RegisterReflection();
    SILO_RegisterReflection();
    TRANSPORT_RegisterReflection();
    NAVIGATOR_RegisterReflection();
    UNIT_RegisterContainers();
    ECON_RegisterEventArchive();
    ANIMATOR_RegisterArchive();
    UNIT_RegisterAiLinks();
    static SerConstructHelper<Unit> create(Construct,[](void* p){delete static_cast<Unit*>(p);});
    static SerSaveConstructHelper<Unit> save(SaveArgs);
    static SerSaveLoadHelper<Unit> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
