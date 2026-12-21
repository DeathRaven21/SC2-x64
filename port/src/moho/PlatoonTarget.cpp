#include "PlatoonTarget.h"
#include "BoundsTree.h"
#include "AiReconDB.h"
#include "ReconBlip.h"
#include <algorithm>
#include "AiAttacker.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <limits>

namespace Moho {
bool CSquad::CanAttack(Unit& target) const {
    if (target.HasFlag(1) || target.HasState(UNITSTATE_Attached)) return false;
    for (auto* entity:mMembers) {
        auto* actor=static_cast<Unit*>(entity);
        if (!actor || actor->IsDead() || !actor->mAttacker) continue;
        if (actor->mAttacker->CanTargetEntity(*actor,&target)) return true;
    }
    return false;
}

Unit* CPlatoon::FindTarget(ESquadClass kind,EAlliance alliance,bool requireAttack,
                           const gpg::Vector3& point,float radius) const {
    auto* squad=GetSquad(kind);
    if (!squad || !mSim || !mSim->mRules || !mArmy || !mArmy->GetBrain()) return nullptr;
    auto priorities=squad->TargetPriorities();
    const auto& all=mSim->mRules->LookupCategory("ALLUNITS");
    auto candidates=mArmy->GetBrain()->GetUnitsAroundPoint(all,point,radius,alliance);
    Unit* best=nullptr;
    unsigned bestRank=99999;
    float bestDistance=std::numeric_limits<float>::infinity();
    for (auto* entity:candidates.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit || (requireAttack && !squad->CanAttack(*unit))) continue;
        auto* bp=unit->GetUnitBlueprint();
        if (!bp) continue;
        unsigned rank=0;
        for (const auto& category:priorities) {
            if (++rank>bestRank) break;
            if (!category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
            const auto& pos=unit->GetPosition();
            float dx=point.x-pos.x,dy=point.y-pos.y,dz=point.z-pos.z;
            float distance=dz*dz+dy*dy+dx*dx;
            if (rank<bestRank || distance<bestDistance) {
                best=unit;
                bestRank=rank;
                bestDistance=distance;
            }
            break;
        }
    }
    return best;
}
namespace {
float Cost(const RUnitBlueprint& bp) {
    return bp.mEconomy.mMassValue+bp.mEconomy.mEnergyValue;
}

float NearbyDefenses(Unit& target,const EntityCategory& category) {
    auto* footprint=target.GetFootprint();
    auto* brain=target.mArmy?target.mArmy->GetBrain():nullptr;
    if (!footprint || !brain) return 0;
    float radius=10.f*float(std::max(footprint->mSizeX,footprint->mSizeZ));
    auto units=brain->GetUnitsAroundPoint(category,target.GetPosition(),radius,ALLIANCE_Ally);
    float total=0;
    for (auto* e:units.mMembers) {
        auto* bp=static_cast<Unit*>(e)->GetUnitBlueprint();
        if (bp && !bp->mResolvedWeapons.empty()) total+=Cost(*bp);
    }
    return total;
}
} // namespace

Unit* SelectReconTarget(const CPlatoon& platoon,ESquadClass kind,const EntityCategory& category,
                        PlatoonTargetMetric metric,EAlliance side,bool requireAttack,
                        const gpg::Vector3& origin,float radius) {
    auto* squad=platoon.GetSquad(kind);
    auto* recon=platoon.mArmy?platoon.mArmy->GetRecon():nullptr;
    if (!squad || !recon) return nullptr;
    Unit* selected=nullptr;
    float best=-1.f;
    for (auto* blip:recon->Blips()) {
        auto* u=blip?blip->mSource.Get():nullptr;
        if (!u || u->IsDead()) continue;
        auto* bp=u->GetUnitBlueprint();
        if (!bp || !category.mSet.Contains(unsigned(bp->mBlueprintOrdinal)) ||
            u->HasState(UNITSTATE_Attached) || platoon.mArmy->AllianceTo(u->mArmy)!=side) continue;
        // Only the range gate ignores vertical separation. The nearest and
        // farthest scores then use all three coordinates, in z,y,x order.
        auto delta=u->GetPosition()-origin;
        if (radius>0 && delta.z*delta.z+delta.x*delta.x>radius*radius) continue;
        float score;
        bool maximize=false;
        switch (metric) {
        case PlatoonTargetMetric::Farthest: maximize=true; [[fallthrough]];
        case PlatoonTargetMetric::Nearest:
            score=delta.z*delta.z+delta.y*delta.y+delta.x*delta.x;
            break;
        case PlatoonTargetMetric::HighestCost:
            score=Cost(*bp);maximize=true;
            break;
        case PlatoonTargetMetric::LowestDefenses:
            score=NearbyDefenses(*u,category);
            break;
        case PlatoonTargetMetric::LowestHealth:
            score=u->mVariable.mUnknown1C[0];
            break;
        default: continue;
        }
        if (!(best<0 || (maximize?score>best:score<best))) continue;
        if (requireAttack && !squad->CanAttack(*u)) continue;
        best=score;
        selected=u;
    }
    return selected;
}

Unit* SelectReconTarget(const CPlatoon& platoon,ESquadClass kind,const EntityCategory& category,
                        PlatoonTargetMetric metric,EAlliance side,bool requireAttack) {
    auto* squad=platoon.GetSquad(kind);
    if (!squad) return nullptr;
    auto position=squad->Position();
    if (!draw::CompareVectorBytes(position,{})) return nullptr;
    return SelectReconTarget(platoon,kind,category,metric,side,requireAttack,position,-1.f);
}
} // namespace Moho
