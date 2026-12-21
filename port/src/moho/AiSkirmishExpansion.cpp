#include "AiSkirmishStrategicManager.h"
#include "AiSkirmishBaseState.h"
#include "AiMarker.h"
#include "AiSkirmishGlobalUtility.h"
#include "BoundsTree.h"
#include "CommandPath.h"
#include "GameRules.h"
#include "NavigationGoal.h"
#include "Platoon.h"
#include "CAiBrain.h"
#include "GameSort.h"
#include "InfluenceMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
using Point=gpg::Vector3;
float DistanceSq(const Point& a,const Point& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}

int ExpansionThreat(const AiSkirmishStrategicManager& manager,const Point& p) {
    auto* map=manager.mBrain->mArmy->GetInfluenceMap();
    if (!map) throw std::logic_error("missing skirmish influence map");
    return map->ThreatAt(p,1,false,THREATTYPE_Overall,-1);
}

// Both expansion responses stop at the first in-range location more than
// 20 percent beyond the best squared distance seen so far.
struct Candidates {
    std::vector<Point> points;
    float best=-1;

    bool Consider(const AiSkirmishStrategicManager& manager,const Point& p,const AiSkirmishBase& nearest) {
        auto* team=manager.mTeam;
        auto* other=team ? team->TeammateNearest(*manager.mBrain->mArmy,p):nullptr;
        float d=std::min(DistanceSq(nearest.mPosition,p),other ? DistanceSq(other->mPosition,p):999999.f);
        float range=manager.mArchetype->mExpansionRange;
        if (d<range*range) {
            if (best>0 && d>best*1.2f) return false;
            if (best<0 || d<best) best=d;
            points.push_back(p);
        }
        return true;
    }
};
} // namespace

bool AiSkirmishStrategicManager::StartOccupied(const Point& point) const {
    for (auto* army:mBrain->mSim->mArmies) {
        if (!army) continue;
        auto start=army->GetStartPosition();
        // 0x960d66 discards the sampled terrain height before the distance test.
        if (DistanceSq(point,{start.x,0,start.y})<6400.f) return !army->mVariable.mUnknown160;
    }
    return false;
}

AiSkirmishBase* AiSkirmishStrategicManager::NearestActive(const Point& p) const {
    AiSkirmishBase* found=nullptr;
    float best=-1;
    for (const auto& [name,base]:mBases) {
        if (!base || !base->mState->mActive) continue;
        float d=DistanceSq(p,base->mPosition);
        if (best<0 || d<=best) {
            found=base;
            best=d;
        }
    }
    return found;
}

std::vector<Point> AiSkirmishStrategicManager::ExpansionMarkers() const {
    auto* markers=mBrain->mSim->mGraphs;
    if (!markers) throw std::logic_error("missing skirmish markers");
    std::vector<Point> result;
    for (auto kind:{MARKERTYPE_ExpansionArea,MARKERTYPE_BaseMarker}) {
        for (const auto& marker:markers->Markers(kind)) {
            const auto& p=marker.mPosition;
            if (HasBaseAt(p) || StartOccupied(p)) continue;
            if (mTeam && mTeam->mArmies.size()>1 && mTeam->TeammateHasBase(*mBrain->mArmy,p)) continue;
            result.push_back(p);
        }
    }
    return result;
}

void AiSkirmishStrategicManager::SortExpansionMarkers(std::vector<Point>& points,bool weighted,int budget) const {
    auto score=[&](const Point& p) {
        // The weighted comparator uses IEEE division even for an empty deposit list.
        float count=weighted ? float(LocalDeposits(p,100.f).size()):1.f;
        float sum=0;
        for (const auto& [name,base]:mBases) {
            if (base && base->mState->mActive) sum+=DistanceSq(p,base->mPosition)/count;
        }
        return sum;
    };
    GameSort(points.begin(),points.end(),budget,[&](const Point& a,const Point& b) {
        return score(a)<score(b);
    });
}

void AiSkirmishStrategicManager::ClearResourceExpansionBase() {
    auto* initial=FindBase("INITIAL");
    AiSkirmishBase* inactive=nullptr;
    float best=-1;
    for (const auto& [name,base]:mBases) {
        if (!base || base->mState->mActive) continue;
        if (!initial) throw std::logic_error("missing initial skirmish base");
        float d=std::sqrt(DistanceSq(base->mPosition,initial->mPosition));
        if (best<0 || d<best) {
            best=d;
            inactive=base;
        }
    }
    if (inactive) {
        mClearExpansionPosition=inactive->mPosition;
        return;
    }
    auto markers=ExpansionMarkers();
    SortExpansionMarkers(markers,false,int(markers.size()));
    Candidates candidates;
    for (const auto& p:markers) {
        if (LocalDeposits(p,100.f).empty() || ExpansionThreat(*this,p)<=10) continue;
        auto* nearest=NearestActive(p);
        if (nearest && !candidates.Consider(*this,p,*nearest)) break;
    }
    if (!candidates.points.empty()) mClearExpansionPosition=candidates.points.front();
}
bool AiSkirmishGlobalUtility::ScheduleExpansion(SimArmy& army) {
    if (mExpansionQueue.empty() && mLastExpansionTick!=mSim->mTick) {
        mLastExpansionTick=mSim->mTick;
        return true;
    }
    if (std::find(mExpansionQueue.begin(),mExpansionQueue.end(),&army)==mExpansionQueue.end())
        mExpansionQueue.push_back(&army);
    return false;
}

void AiSkirmishGlobalUtility::ProcessExpansion() {
    if (!mActive || mExpansionQueue.empty() || mLastExpansionTick==mSim->mTick) return;
    auto* army=mExpansionQueue.front();
    auto* brain=army ? army->GetBrain():nullptr;
    auto* manager=brain ? brain->GetStrategicManager():nullptr;
    if (!manager) throw std::logic_error("queued expansion has no skirmish manager");
    mLastExpansionTick=mSim->mTick;
    manager->Expand();
    mExpansionQueue.erase(mExpansionQueue.begin());
}

void AiSkirmishStrategicManager::StartResourceExpansionBase() {
    auto* global=mBrain->mSim->mSkirmish;
    if (!global || !mBrain->mArmy) throw std::logic_error("missing skirmish expansion services");
    if (global->ScheduleExpansion(*mBrain->mArmy)) Expand();
}

namespace {
bool HasTransport(SimArmy& army) {
    auto* pool=army.FindPlatoon("ArmyPool");
    if (!pool) return false;
    UnitSet transports;
    auto& category=army.GetSim()->mRules->LookupCategory("TRANSPORTATION");
    pool->Select(SQUADCLASS_Unassigned,category,1000,transports);
    return !transports.mMembers.empty();
}

void SetExpansionBudget(AiSkirmishResourceManager& budget) {
    auto add=[&](ESkirmishResourceType type,float mass,float massCap,float energy,float energyCap) {
        budget.AddType(type,ECON_MASS,mass,massCap);
        budget.AddType(type,ECON_ENERGY,energy,energyCap);
    };
    add(ESKIRMISHRES_Defense,.05f,250,0,-1);
    add(ESKIRMISHRES_Artillery,0,-1,0,-1);
    add(ESKIRMISHRES_LandUnits,0,-1,0,-1);
    add(ESKIRMISHRES_AirUnits,0,-1,0,-1);
    add(ESKIRMISHRES_NavalUnits,0,-1,0,-1);
    add(ESKIRMISHRES_Expansion,.25f,400,.25f,1000);
    add(ESKIRMISHRES_Experimentals,.05f,1800,.05f,15000);
    add(ESKIRMISHRES_Misc,.05f,-1,.05f,-1);
}
} // namespace

void AiSkirmishStrategicManager::Expand() {
    auto& army=*mBrain->mArmy;
    auto& sim=*mBrain->mSim;
    if (army.GetNoRushTicks()>0) return;
    for (auto& [name,base]:mBases) {
        if (base && !base->mState->mActive && ExpansionThreat(*this,base->mPosition)<10) {
            base->mState->mActive=true;
            mClearExpansionPosition={};
            return;
        }
    }
    if (draw::CompareVectorBytes(mClearExpansionPosition,{}) && mTeam && mTeam->mArmies.size()>1 &&
        mTeam->TeammateHasBase(army,mClearExpansionPosition)) mClearExpansionPosition={};
    auto markers=ExpansionMarkers();
    if (markers.empty()) return;
    SortExpansionMarkers(markers,true,int(markers.size()));
    Candidates candidates;
    bool blocked=false;
    for (const auto& p:markers) {
        if (ExpansionThreat(*this,p)>10) {
            blocked=true;
            continue;
        }
        if (LocalDeposits(p,100.f).empty()) continue;
        auto* nearest=NearestActive(p);
        if (!nearest) continue;
        const bool transport=HasTransport(army);
        const auto move=sim.mWaterChecks ? PMT_Land_Medium_Water_Surface:PMT_Land_Medium;
        if (!PathConnected(sim,move,TruncatedCell(nearest->mPosition),TruncatedCell(p)) && !transport) continue;
        if (!candidates.Consider(*this,p,*nearest)) break;
    }
    if (candidates.points.empty()) {
        if (blocked && !draw::CompareVectorBytes(mClearExpansionPosition,{})) mEvents->BaseUnableToExpand();
        return;
    }
    if (!sim.mRandom) throw std::logic_error("missing skirmish random stream");
    unsigned index=sim.mRandom->mTwister.Integer(0,unsigned(candidates.points.size()));
    mClearExpansionPosition={};
    auto* base=AddBase("NewBase"+std::to_string(mExpansionCount),candidates.points[index],100.f);
    if (!base) throw std::logic_error("duplicate skirmish expansion base");
    SetExpansionBudget(*base->mResources);
    base->mState->mNeedEngineer=true;
    base->ApplyTemplate(PickExpansionBase(),false);
    ++mExpansionCount;
}
} // namespace Moho
