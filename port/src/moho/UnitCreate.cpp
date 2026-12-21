#include "UnitCreate.h"
#include "AiAttacker.h"
#include "AiBuilder.h"
#include "ArmyStats.h"
#include "BuildOccupancy.h"
#include "CommandInteract.h"
#include "EntityDB.h"
#include "EntityIntel.h"
#include "EntityScript.h"
#include "EntitySpatial.h"
#include "GameRules.h"
#include "GridLine.h"
#include "InfluenceMap.h"
#include "InstanceCounter.h"
#include "LuaVectorMath.h"
#include "NavigationManager.h"
#include "RaisedPlatformIndex.h"
#include "RandomStream.h"
#include "SharedRandom.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitAnimation.h"
#include "UnitArmor.h"
#include "UnitBlueprint.h"
#include "UnitComponents.h"
#include "UnitCreated.h"
#include "UnitInitialization.h"
#include "UnitLayer.h"
#include "UnitLifecycle.h"
#include "UnitMesh.h"
#include "UnitMotion.h"
#include "UnitNavigation.h"
#include "UnitTerrain.h"
#include "gpg/Str.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter units{"class Moho::Unit"};

void Place(Unit& unit,const SUnitCreationData& data) {
    auto& sim=*unit.mSim;
    auto& bp=*data.mBlueprint;
    auto& owner=unit.EnsureLifecycle();
    auto* recon=unit.mArmy->GetRecon();
    if (!recon) throw std::logic_error("unit creation requires army reconnaissance");
    owner.mIntel=std::make_unique<CIntel>(sim,*recon,bp.mIntel);
    unit.mSpatial->intel=owner.mIntel.get();
    unit.mGuards.mMembers.ResetStorage();
    auto pose=data.mPose;
    auto* random=sim.mRandom ? &sim.mRandom->mTwister : nullptr;
    if (!data.mFlag24) {
        if (bp.mDisplay.mSpawnRandomRotation && bp.Query10()) {
            if (!random) throw std::logic_error("unit rotation requires a simulation random stream");
            auto angle=RandomRange(*random,-0.5235987901687622f,0.5235987901687622f);
            pose.rotation=draw::AxisAngle({0,1,0},float(angle));
        } else pose.rotation={1,0,0,0};
    }

    auto name=gpg::STR_ToLower(bp.mDisplay.mPlaceholderMeshName.c_str());
    auto* fallback=name.empty()?nullptr:sim.mRules->FindMesh(RResId(("/units/"+name+"/"+name+"_mesh").c_str()));
    if (!unit.mVariable.mScmResource)
        SetUnitMesh(unit,bp.ChooseMesh(random),fallback,true,1);
    InitializeUnitAnimation(unit);
    if (!bp.mVendor.mVendorName.empty()) {
        if (auto* vendor=sim.mRules->FindVendor(RResId(bp.mVendor.mVendorName.c_str()))) {
            owner.mVendor=std::make_unique<UnitVendor>(UnitVendor{&unit,vendor});
            unit.mVendor=owner.mVendor.get();
        }
    }

    ChangeUnitLayer(unit,ResolveUnitLayer(unit,pose.position,ELayer(data.mMode)));
    UpdateUnitTerrain(unit,pose.position);
    if (!data.mFlag25)
        pose.position.y=float(sim.mMap->UnitHeight(unit.mVariable.mLayer,pose.position,
                                                    unit.GetAttributes().mValues[1]));
    unit.mPendingCoords=pose;
    unit.ApplyPending();
    unit.ApplyPending();
    if (!unit.mActor) throw std::logic_error("unit creation requires an animation pose");
    InitializeUnitPoses(unit);
}

void StartBuilder(Unit& unit,RUnitBlueprint& bp) {
    if (bp.mEconomy.mBuildableCategory.empty() && !unit.HasCategory("REBUILDER") &&
        !unit.HasCategory("CAPTURE")) return;
    InstallUnitBuilder(unit);
    if (unit.HasCategory("FACTORY")) {
        unit.mBuilder->SetEnabled(true);
        if (!unit.mUnitMotion) {
            auto& position=unit.GetPosition();
            auto area=bp.SkirtBounds({position.x,position.z});
            ReserveCommandArea(unit,{FloorToInt(area.x0),FloorToInt(area.y0),
                                     int(0u-unsigned(FloorToInt(-area.x1))),int(0u-unsigned(FloorToInt(-area.y1)))},false);
        }
    }
    for (auto& arm:bp.mBuild.mBuildArmManipulators) unit.mBuilder->AddArm(arm);
}

void CreateComponents(Unit& unit,const SUnitCreationData& data) {
    auto& bp=*data.mBlueprint;
    auto movement=bp.mPhysics.mMotionType;
    InstallUnitMotion(unit,movement);
    if (movement!=RULEUMT_None) unit.mUnitVariable.mMovement=movement;
    if (!unit.mNavigator && bp.mPhysics.mOccupyGround) {
        unit.AddPathBlocker();
        unit.EnsureLifecycle().mFootprintMarked=true;
    }
    InstallUnitWeapons(unit,false);
    SetUnitConstructionCosts(unit);
    if (auto* attacker=unit.mAttacker) {
        const auto& label=bp.mAI.mAttacker.mPrimaryWeapon;
        auto* weapon=label.empty()?attacker->WeaponAt(0):attacker->WeaponByLabel(label);
        attacker->SetPrimaryWeapon(weapon);
    }
    if (unit.HasCategory("SILO")) InstallUnitSilo(unit);
    InstallUnitAbilities(unit);
    StartBuilder(unit,bp);
    if ((unsigned(unit.GetAttributes().mCommandCaps)&0x100) || unit.HasCategory("PODSTAGINGPLATFORM") ||
        unit.HasCategory("TELEPORTATIONTERMINUS"))
        InstallUnitTransport(unit);

    InstallUnitQueues(unit);
    InstallUnitDispatchers(unit);
    UnitSet initial;
    initial.Insert(&unit);
    unit.mArmy->AssignToPlatoon(initial,"ArmyPool");
    if (unit.mBuilder && unit.mBuilder->IsEnabled()) unit.mBuilder->InitialRally();

    ApplyUnitArmor(unit);
    auto& owner=unit.EnsureLifecycle();
    if (auto* influence=unit.mArmy->GetInfluenceMap()) {
        influence->Insert(unit.GetId(),unit.GetPosition(),bp);
        owner.mInfluence=true;
    }
    NotifyUnitCreated(unit,data);
    owner.mIndexed=true;
    unit.mArmy->UnitAdded(unit);
    owner.mEngineer=unit.HasCategory("ENGINEER");
    owner.mNaval=unit.HasCategory("NAVAL");
    unit.mUnknown9AF=unit.HasCategory("AIR");
    owner.mGridBasedMotion=unit.HasCategory("GRIDBASEDMOTION");
    RegisterUnitNavigation(unit);
    if (unit.mUnitAnimation) unit.mUnitAnimation->Dispatch("Created");
    if (auto* platforms=unit.mSim->mOccupancy->platforms) {
        if (!unit.mUnitMotion) {
            if (!bp.mPhysics.mRaisedPlatforms.empty()) owner.mPlatform=platforms->Attach(unit);
        } else if (!unit.mUnknown9AF) platforms->Refresh(unit);
    }
}
} // namespace

int ActiveUnitInstances() { return units.Update(0); }

void CountUnitInstance(Unit& unit) {
    auto& state=unit.EnsureLifecycle();
    if (state.mCounted) return;
    units.Update(1);
    state.mCounted=true;
}

Unit* SimSpawnService::ConstructUnit(const SUnitCreationData& data) {            // 0x7958b0
    auto* sim=data.mArmy ? data.mArmy->GetSim() : nullptr;
    if (!sim || !sim->mEntities || !sim->mRules || !data.mBlueprint)
        throw std::logic_error("unit creation requires a simulation, rules, entity database and blueprint");
    unsigned army=data.mArmy->mConstant.mIndex;
    if (army>=sim->mArmies.size() || sim->mArmies[army]!=data.mArmy)
        throw std::logic_error("unit army is not registered with this simulation");
    auto& db=*sim->mEntities;
    auto id=db.Allocate(army<<20);
    std::unique_ptr<Unit> active;
    try {
        active=std::make_unique<Unit>(*sim,*data.mBlueprint,id,0x100);
    } catch (...) {
        // Entity releases a bound ID during unwinding. Before Bind, the
        // reservation still exists with a null address.
        for (const auto& entry:db.ArmyRange(army))
            if (entry.first==id.value && !entry.second) { db.Release(id);break; }
        throw;
    }
    auto& unit=*active;
    CountUnitInstance(unit);
    InitializeUnitConstants(unit.mUnitConstant);
    unit.mRelatedUnit.Set(data.mBuilder);
    unit.mLastBuildTick=sim->mTick;
    unit.mUnknown9B2=true;
    InitializeUnitAttributes(unit,data);
    CallEntityMethod(unit,"OnPreCreate");
    Place(unit,data);
    CreateComponents(unit,data);
    return Adopt(std::move(active))->AsUnit();
}

void ReleaseSpawnedUnit(Unit& unit) {
    auto* state=unit.mLifecycle.get();
    if (!state || !state->mCounted) return;
    state->mCounted=false;
    if (unit.mNavigationAgent) {
        if (auto* manager=dynamic_cast<NavigationManager*>(unit.mSim->mGroupPlanner))
            manager->RemoveAgent(unit.mNavigationAgent);
        unit.mNavigationAgent=nullptr;
    }
    auto* army=unit.mArmy;
    if (state->mIndexed && army) army->UnitRemoved(unit);
    unit.ReleaseCommandHandlers();
    UnitLifecycle::ReleaseComponents(unit,state,true);
    state->mArmor.clear();
    unit.mUnitVariable.mAbilities.ResetStorage();
    unit.mUnitVariable.mUpgrades.ResetStorage();
    if (state->mInfluence && army && army->GetInfluenceMap()) army->GetInfluenceMap()->Remove(unit.GetId());
    unit.mGuardFormation.reset();
    if (state->mFootprintMarked || state->mObstacleInstalled) unit.RemovePathBlocker();
    if (state->mPlatform) unit.mSim->mOccupancy->platforms->Detach(unit);
    // A failed construction can reach here before any creation stats were credited.
    if (army && state->mIndexed) {
        auto* bp=unit.GetUnitBlueprint();
        if (unit.mVariable.mUnknown114)
            army->GetStats()->AddBlueprintStat("Units_BeingBuilt",bp,-1);
        else if (bp->mGeneral.mCapCost>0 || unit.HasCategory("COMMAND")) {
            army->GetStats()->AddBlueprintStat("Units_Active",bp,-1);
            army->GetStats()->Add("Units_Active",-1);
        }
    }
    UnitSet guards;
    guards.mMembers=unit.mGuards.mMembers;
    for (auto* guard:guards.mMembers) if (guard) guard->AsUnit()->SetGuardTarget(nullptr);
    unit.mGuards.mMembers.ResetStorage();
    unit.SetGuardTarget(nullptr);
    if (army) army->RemoveFromPlatoon(unit);
    ReleaseCommandArea(unit);
    unit.mUnitAnimation=nullptr;
    unit.mAnimationMap=nullptr;
    unit.mCostumes=nullptr;
    state->mAnimation.reset();
    if (unit.mSpatial) unit.mSpatial->intel=nullptr;
    units.Update(-1);
}
} // namespace Moho
