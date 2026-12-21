#include "PlatoonSilo.h"
#include "AiAttacker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandCosts.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "IssueCommand.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "Platoon.h"
#include "PlatoonTeleport.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include <limits>

namespace Moho {
// 0x8d4850. The original assumes a nonempty platoon with a live unit.
PlatoonAntiNukeTask::PlatoonAntiNukeTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto units=mPlatoon->Units();
    for (auto* member:units.mMembers) {
        auto* launcher=static_cast<Unit*>(member);
        if (!launcher || launcher->IsDead()) continue;
        mLauncher.Set(launcher);
        if (launcher->mSiloBuild) mWeapon=launcher->mSiloBuild->Weapon(1);
        break;
    }
}

int PlatoonAntiNukeTask::Execute() {
    auto* unit=mLauncher.Get();
    if (!unit || unit->IsDead() || !unit->mSiloBuild) return kTaskDone;
    if (unit->mSiloBuild->IsBuilding(1)) return 100;

    UnitSet selected;
    selected.Insert(unit);
    auto* brain=unit->mArmy->GetBrain();
    auto* base=unit->mSkirmishBase;
    if (!base || !base->mResources || !brain || !mWeapon || !mWeapon->mBlueprint) return kTaskDone;
    auto* strategy=brain->GetStrategicManager();
    if (!strategy) return kTaskDone;
    auto available=[&](EEconResource r) {
        return base->mResources->Available(ESKIRMISHRES_All,r)+
               strategy->mResources->Available(ESKIRMISHRES_All,r);
    };
    auto& ammo=mWeapon->mBlueprint->mAmmo;
    float mass=available(ECON_MASS);
    float energy=available(ECON_ENERGY);
    if (!(mass>=ammo.mMassCost && energy>=ammo.mEnergyCost)) return 100;
    SUnitCommand order(UNITCOMMAND_BuildSiloAntiNuke);
    UNIT_IssueCommand(*mSim,order,selected,false,UNIT_CanIssueCommand);
    const float ticks=ammo.mBuildTime*10.f;
    return ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks):std::numeric_limits<int>::min();
}

PlatoonNukeTask::PlatoonNukeTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mPlatoon->mFlag12F=true;
    mRange=mPlatoon->MaxRange();
}

int PlatoonNukeTask::Build(AiSkirmishStrategicManager& strategy) {
    auto* base=strategy.FindBase("INITIAL");
    if (!base || !base->mResources) return kTaskDone;
    auto available=[&](EEconResource r) {
        return base->mResources->Available(ESKIRMISHRES_All,r)+
               strategy.mResources->Available(ESKIRMISHRES_All,r);
    };
    const float mass=available(ECON_MASS);
    const float energy=available(ECON_ENERGY);
    auto units=mPlatoon->Units();
    UnitSet defenses,missiles;
    mArmed=mLaunchers=0;
    float allocatedMass=0.f,allocatedEnergy=0.f;
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead() || !unit->mSiloBuild) continue;
        ++mLaunchers;
        auto& silo=*unit->mSiloBuild;
        if (silo.Ammo(2)>0) ++mArmed;
        auto* attacker=unit->mAttacker;
        for (unsigned i=0;attacker && i<attacker->WeaponCount();++i) {
            auto* weapon=attacker->WeaponAt(i);
            if (!weapon || !weapon->mBlueprint) continue;
            auto& bp=*weapon->mBlueprint;
            auto allocate=[&](UnitSet& selected) {
                if (silo.IsBuilding(1) || silo.IsBuilding(2)) return false;
                float nextMass=allocatedMass+bp.mAmmo.mMassCost;
                float nextEnergy=allocatedEnergy+bp.mAmmo.mEnergyCost;
                if (!(mass>nextMass && energy>nextEnergy)) return false;
                selected.Insert(unit);
                allocatedMass=nextMass;
                allocatedEnergy=nextEnergy;
                return true;
            };
            if (bp.mAntiNukeWeapon && strategy.TestFlag("NukesSpotted") &&
                silo.Ammo(1)<3 && allocate(defenses)) continue;
            if (bp.mNukeWeapon && allocate(missiles) && mMissileMass<0.f)
                mMissileMass=bp.mAmmo.mMassCost;
        }
    }
    if (!defenses.mMembers.empty()) {
        SUnitCommand order(UNITCOMMAND_BuildSiloAntiNuke);
        UNIT_IssueCommand(*mSim,order,defenses,false,UNIT_CanIssueCommand);
    }
    if (missiles.mMembers.empty()) return 100;
    SUnitCommand order(UNITCOMMAND_BuildSiloNuke);
    UNIT_IssueCommand(*mSim,order,missiles,false,UNIT_CanIssueCommand);
    if (mArmed>0 && mMissileMass>0.f && mPlatoon->mArmy->GetNoRushTicks()<=0) {
        ++mPhase;
        return kTaskAgain;
    }
    return 50;
}

int PlatoonNukeTask::Launch(AiSkirmishStrategicManager& strategy,const gpg::Vector3& origin) {
    auto& brain=*strategy.mBrain;
    auto& map=*brain.mArmy->GetInfluenceMap();
    int ring=int(mRange/float(map.mCellSize));
    int nearby=int(40.f/float(map.mCellSize));
    std::vector<ThreatSample> cells;
    map.EnemyThreatsAround(cells,origin,ring,THREATTYPE_Economy);
    if (cells.empty()) return 50; // Keep checking the map in the firing phase.
    gpg::Vector3 goal{};
    int best=-1,needed=0;
    for (auto& cell:cells) {
        if (cell.mThreat<=1) break;
        auto xy=TruncatedCell(cell.mPosition);
        if (!AdjustPathCell(*mSim,PMT_Land_Small_Water_Surface,xy,0xfe,20)) continue;
        gpg::Vector3 point{float(xy.x),mSim->mMap->TerrainSample(xy.x,xy.z),float(xy.z)};
        auto count=[&](const char* name) {
            auto cat=mSim->mRules->ParseCategory(name);
            return brain.CountEnemyUnitsAlongLine(cat,origin,point);
        };
        int counters=count("STRATEGIC ANTIMISSILE");
        int redirectors=count("STRATEGIC MISSILEREDIRECTOR");
        int economy=map.ThreatAt(point,1,true,THREATTYPE_Economy,ALLIANCE_Enemy);
        auto friendly=map.ThreatAt(point,nearby,true,THREATTYPE_AntiSurface,ALLIANCE_Ally);
        if (best<0 && counters>=mArmed-1 && counters<mLaunchers-1) {
            mPhase=0;
            return 100;
        }
        if (best>0 && best>economy) continue;
        if (counters>=mArmed-1 || redirectors>0 || std::int16_t(-friendly)>0) continue;
        float mass=strategy.StructureMass(point,40.f,ALLIANCE_Enemy);
        // The original writes the salvo size before testing the candidate value.
        needed=counters>0?counters+2:1;
        if (float(needed)*mMissileMass>mass) continue;
        goal=point;
        best=economy;
    }
    if (!draw::CompareVectorBytes(goal,{})) {
        mPhase=0;
        return 50;
    }
    auto units=mPlatoon->Units();
    UnitSet selected;
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead() || !unit->mSiloBuild) continue;
        if (unit->mSiloBuild->Ammo(2)>0) {
            selected.Insert(unit);
            if (--needed<=0) break;
        }
    }
    if (!selected.mMembers.empty()) {
        SUnitCommand order(UNITCOMMAND_Nuke);
        order.mTarget={STITARGET_Position,{0xf0000000u},goal};
        UNIT_IssueCommand(*mSim,order,selected,false,UNIT_CanIssueCommand);
    }
    mPhase=0;
    return 250;
}

int PlatoonNukeTask::Execute() {
    auto& p=*mPlatoon;
    auto origin=PlatoonPosition(p);
    if (auto* other=p.mArmy->FindMergePlatoon(origin,150.f,p,p.mController->mType)) {
        p.Assign(other->Units(),SQUADCLASS_Attack);
        mPhase=0;
    }
    auto* strategy=p.mArmy->GetBrain()->GetStrategicManager();
    if (!strategy) return kTaskDone;
    if (!mPhase) return Build(*strategy);
    if (mPhase==1) return Launch(*strategy,origin);
    return 1;
}

// 0x8ff3f0. Keep both weak links since weapons can vanish independently.
PlatoonShieldMelterTask::PlatoonShieldMelterTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    mRange=mPlatoon->MaxRange();
    auto units=mPlatoon->Units();
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead()) continue;
        mLauncher.Set(unit);
        auto* attacker=unit->mAttacker;
        for (unsigned i=0;attacker && i<attacker->WeaponCount();++i) {
            auto* weapon=attacker->WeaponAt(i);
            if (weapon && weapon->mBlueprint && weapon->mBlueprint->mNukeWeapon) {
                mWeapon.Set(weapon);
                break;
            }
        }
        break;
    }
}

int PlatoonShieldMelterTask::Execute() {
    auto* unit=mLauncher.Get();
    auto* weapon=mWeapon.Get();
    if (!unit || unit->IsDead() || !weapon) return kTaskDone;
    auto* brain=mPlatoon->mArmy->GetBrain();
    if (!mPhase) {
        auto* strategy=brain->GetStrategicManager();
        auto* silo=unit->mSiloBuild;
        if (!strategy || !silo) return kTaskDone;
        auto& budget=*strategy->mResources;
        float mass=budget.Available(ESKIRMISHRES_All,ECON_MASS);
        float energy=budget.Available(ESKIRMISHRES_All,ECON_ENERGY);
        if (!silo->IsBuilding(2)) {
            if (silo->Full(2) && brain->mArmy->GetNoRushTicks()<=0) {
                ++mPhase;
                return kTaskAgain;
            }
            auto& ammo=weapon->mBlueprint->mAmmo;
            if (mass>ammo.mMassCost && energy>ammo.mEnergyCost) {
                UnitSet selected;
                selected.Insert(unit);
                SUnitCommand order(UNITCOMMAND_BuildSiloEMP);
                UNIT_IssueCommand(*mSim,order,selected,false,UNIT_CanIssueCommand);
            }
        }
        return 50;
    }
    if (mPhase!=1) return 1;
    auto& map=*brain->mArmy->GetInfluenceMap();
    std::vector<ThreatSample> cells;
    int ring=int(mRange/float(map.mCellSize));
    int nearby=int(mRadius/float(map.mCellSize));
    map.EnemyThreatsAround(cells,PlatoonPosition(*mPlatoon),ring,THREATTYPE_Economy);
    gpg::Vector3 goal{};
    int best=-1;
    for (auto& cell:cells) {
        if (cell.mThreat<=0) break;
        auto xy=TruncatedCell(cell.mPosition);
        if (!AdjustPathCell(*mSim,PMT_Land_Small_Water_Surface,xy,0xfe,20)) continue;
        gpg::Vector3 point{float(xy.x),mSim->mMap->TerrainSample(xy.x,xy.z),float(xy.z)};
        auto cat=mSim->mRules->ParseCategory("STRUCTURE SHIELD");
        int shields=brain->CountAllianceUnits(cat,point,50.f,true,ALLIANCE_Enemy);
        int economy=map.ThreatAt(point,1,true,THREATTYPE_Economy,ALLIANCE_Enemy);
        auto friendly=map.ThreatAt(point,nearby,true,THREATTYPE_AntiSurface,ALLIANCE_Ally);
        int support=std::int16_t(-friendly);
        // 0x8ff849 compares against economy but retains the friendly strength.
        if (best>economy || shields<=2 || support<=30) continue;
        goal=point;
        best=support;
    }
    if (!draw::CompareVectorBytes(goal,{})) return 50;
    UnitSet selected;
    selected.Insert(unit);
    SUnitCommand order(UNITCOMMAND_EMP);
    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
    UNIT_IssueCommand(*mSim,order,selected,false,UNIT_CanIssueCommand);
    mPhase=0;
    return 100;
}
} // namespace Moho
