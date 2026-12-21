#include "PlatoonEngineer.h"
#include "AiConstructionUtility.h"
#include "AiMarker.h"
#include "AiNavigator.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishItem.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonCapture.h"
#include "PlatoonNavigation.h"
#include "PlatoonOrders.h"
#include "PlatoonTransport.h"
#include "PlatoonTransportTask.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
using Spec=RAiSkirmishEngineerBlueprint;

bool Zero(const Vec& v) { return !draw::CompareVectorBytes(v,{}); }
float Distance(const Vec& a,const Vec& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}

AiSkirmishStrategicManager& Strategic(CAiBrain& brain) {
    auto* manager=brain.GetStrategicManager();
    if (!manager) throw std::logic_error("missing engineer strategic manager");
    return *manager;
}
const Spec* Blueprint(const CPlatoon& platoon) {
    return platoon.mItem?dynamic_cast<const Spec*>(platoon.mItem->mBlueprint):nullptr;
}
const RUnitBlueprint& Template(CAiBrain& brain,const Spec& spec) {
    auto* construction=brain.mSim->mConstruction;
    auto* bp=construction?construction->FindTemplate(spec.mUnitToBuild):nullptr;
    if (!bp) throw std::logic_error("missing engineer building template");
    return *bp;
}

const char* RallyMarker(const char* type) {
    for (auto* name:{"LandFactory","AirFactory","ExperimentalGantry","LandGantry","AirGantry",
                     "UtilityGantry","AssaultGantry"})
        if (!std::strcmp(type,name)) return "RallyPoint";
    return !std::strcmp(type,"SeaFactory")?"NavalRallyPoint":nullptr;
}

bool Budget(CAiBrain& brain,AiSkirmishBase& base,Unit& builder,
            const RUnitBlueprint& building,const SEconValue& held) {
    auto& central=*Strategic(brain).mResources;
    if (!base.mResources) throw std::logic_error("missing engineer resource manager");
    auto& local=*base.mResources;
    float mass=local.Reserved(builder,ECON_MASS)+central.Reserved(builder,ECON_MASS);
    float energy=central.Reserved(builder,ECON_ENERGY)+local.Reserved(builder,ECON_ENERGY);
    auto& values=builder.GetAttributes().mValues;
    float costEnergy=building.mEconomy.mEnergyValue*values[21];
    float costMass=building.mEconomy.mMassValue*values[22];
    return !(costEnergy>held.mEnergy || costMass>held.mMass ||
             std::fabs(energy-costEnergy)>0.1 || std::fabs(mass-costMass)>0.1);
}

int Cell(float x) { return x>=-0x1p31f && x<0x1p31f?int(x):INT_MIN; }
} // namespace

PlatoonEngineerBuildTask::PlatoonEngineerBuildTask(PlatoonTask& parent)
    : PlatoonTask(&parent) {
    mBuilder.Set(FirstLiveMember(*mPlatoon));                                 // 0x8cbf30
}

int PlatoonEngineerBuildTask::Plan(CAiBrain& brain,Unit& builder,const Spec& spec) {
    auto& sim=*brain.mSim;
    auto& building=Template(brain,spec);
    auto id=sim.mConstruction->BuildingId(spec.mUnitToBuild,AiConstructionUtility::FactionIndex(builder));
    auto* base=mPlatoon->mSkirmishBase;
    auto* economy=mPlatoon->mArmy->GetEconomy();
    if (!base || !economy) throw std::logic_error("missing engineer base or economy");
    if (!Budget(brain,*base,builder,building,economy->mTotals.mValues[0])) {
        mPhase=3;
        return 10;
    }

    auto layer=mPlatoon->MovementLayer();
    auto* graphs=sim.mGraphs;
    std::string graph="LandGraph";
    if (layer=="Amphibious" && graphs && graphs->HasGraph("AmphibiousGraph")) graph="AmphibiousGraph";
    bool defense=spec.mBuildLocation==SKIRMISHBUILDLOC_DefensivePoint;
    Vec site{};
    if (defense) {
        site=Strategic(brain).FindDefensePosition(spec,builder.GetPosition());
        if (Zero(site))
            gpg::LOG_Printf("AI DEBUG: Army Brain = %i - Couldn't find a location for defensive point building - %s",
                            int(mPlatoon->mArmy->mConstant.mIndex),spec.mBlueprintId.c_str());
    } else if (spec.mBuildLocation==SKIRMISHBUILDLOC_Base || spec.mBuildLocation==SKIRMISHBUILDLOC_MassPoint ||
               spec.mBuildLocation==SKIRMISHBUILDLOC_NavalMarker) {
        site=base->FindBuildPosition(builder,spec,builder.GetPosition());
    }
    if (Zero(site)) {
        mPhase=3;
        return 10;
    }

    for (auto* squad:mPlatoon->mSquads)
        if (squad && squad->mClass!=SQUADCLASS_Unassigned) squad->Stop();
    mSite=site;
    mBuilding=id;
    mFacing={};
    if (!defense && graphs) {
        if (auto* marker=RallyMarker(spec.mUnitToBuild.c_str())) {
            Vec p=graphs->Nearest(marker,site);
            auto r=base->mState->mRadius;
            if (!Zero(p) && Distance(base->mPosition,p)<r*r) mFacing={p.x-site.x,0,p.z-site.z};
        }
    }
    if (!graphs) throw std::logic_error("missing engineer scenario graph utility");
    std::vector<Vec> path;
    float distance=0;
    auto route=[&] {
        graphs->FindPath(graph,path,distance,builder.GetPosition(),mSite,mPlatoon->mArmy->GetInfluenceMap());
    };
    if (!defense) route();
    auto* gate=FindPlatoonTeleporter(*mPlatoon,site);
    auto d=Distance(builder.GetPosition(),site);
    if ((defense ? d>10000.f:distance>1000.f) && gate && Distance(gate->GetPosition(),builder.GetPosition())<15625.f) {
        new PlatoonUseTeleportTask(*this,site,SQUADCLASS_Support);        // 0x905320
    } else {
        bool transport=(defense?d>10000.f:(d>40000.f || distance>1000.f)) && PlatoonCanUseTransports(*mPlatoon);
        if (!transport) {
            if (defense) route();
            if (!UnitCanPathTo(builder,Cell(site.x),Cell(site.z))) {
                if (!PlatoonCanUseTransports(*mPlatoon)) {
                    mPhase=3;
                    return 10;
                }
                transport=true;
            }
        }
        if (transport) {
            new PlatoonTransportTask(*this,site,base->mPosition);          // 0x904960
        } else {
            bool clear=true;
            for (auto& p:path) {
                MovePlatoon(*mPlatoon,p,clear,false,SQUADCLASS_Support,true);
                clear=false;
            }
        }
    }
    ++mPhase;
    return defense?10:kTaskAgain;
}

bool PlatoonEngineerBuildTask::Capture(CAiBrain& brain,Unit& builder) {
    const auto& structures=builder.mSim->mRules->LookupCategory("STRUCTURE");
    auto near=brain.GetUnitsAroundPoint(structures,mSite,10.f,ALLIANCE_Enemy);
    if (near.mMembers.empty()) return false;
    Unit* target=nullptr;
    for (auto* e:near.mMembers) {
        auto* unit=static_cast<Unit*>(e);
        if (unit && !unit->IsDead()) { target=unit;break; }
    }
    new PlatoonEngineerCaptureTask(*this,target);                              // 0x8ce490
    mPhase=3;
    return true;
}

int PlatoonEngineerBuildTask::Place(CAiBrain& brain,Unit& builder) {
    mPrevious=builder.GetPosition();
    if (!builder.mSkirmishItem) {
        mPhase=3;
        return kTaskAgain;
    }
    auto* spec=Blueprint(*mPlatoon);
    if (!spec) throw std::logic_error("missing engineer item");
    auto& building=Template(brain,*spec);
    if (!brain.CanBuildStructureAt(mSite,building,EAlliance(3),0)) {
        if (Capture(brain,builder)) return 10;
        brain.CanBuildStructureAt(mSite,building,EAlliance(3),0);
        mSite={};
        mPhase=++mAttempts>=3?3:0;
        return 10;
    }
    Strategic(brain).mResources->Release(builder);
    if (auto* cmd=brain.BuildStructure(builder,mBuilding.c_str(),mSite,mFacing,0.f)) {
        brain.ReserveBuild(&builder,cmd,{Cell(mSite.x),Cell(mSite.z)});
        ++mPhase;
        mAttempts=0;
    } else mPhase=3;
    return 10;
}

int PlatoonEngineerBuildTask::Monitor(CAiBrain& brain,Unit& builder) {
    if (builder.HasState(5)) return kTaskDone;
    if (Capture(brain,builder)) return 10;
    if (!draw::CompareVectorBytes(mPrevious,builder.GetPosition()) && builder.mNavigator &&
        !draw::CompareVectorBytes(mPrevious,builder.mNavigator->CurrentGoal()) && ++mAttempts>=10) {
        ++mPhase;
        return kTaskAgain;
    }
    mPrevious=builder.GetPosition();
    return 10;
}

int PlatoonEngineerBuildTask::Execute() {
    auto* builder=mBuilder.Get();
    if (!builder || builder->IsDead()) return kTaskDone;
    if (mResult==2) {
        mPhase=3;
        mResult={};
        return 10;
    }
    mPlatoon->mFlag132=false;
    if (unsigned(mPhase)>3) return 1;
    auto& brain=*mPlatoon->mArmy->GetBrain();
    if (mPhase==0) {
        auto* spec=Blueprint(*mPlatoon);
        return spec?Plan(brain,*builder,*spec):1;
    }
    if (mPhase==1) return Place(brain,*builder);
    if (mPhase==2) return Monitor(brain,*builder);
    Strategic(brain).mResources->Release(*builder);
    if (builder->mSkirmishBase) {
        builder->mSkirmishBase->UndoItemStart(*builder);
        builder->mSkirmishBase->UnitIdle(*builder);
    }
    return kTaskDone;
}
} // namespace Moho
