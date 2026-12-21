#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "AiMarker.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CAiBrain.h"
#include "CommandGroups.h"
#include "CommandPath.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho {
namespace {
std::int16_t ToCell(float n) {
    return n>=-2147483648.f && n<2147483648.f ? std::int16_t(int(n)):0;
}
bool Connected(const PathGrid* grid,const gpg::Vector3& point,float x,float z) {
    if (!grid) return false;
    SOCellPos from{ToCell(point.x),ToCell(point.z)},to{ToCell(x),ToCell(z)};
    return SamePathRegion(*grid,from,to);
}
float DistanceTo(const gpg::Vector3& point,float x,float z) {
    float dx=point.x-x,dz=point.z-z;
    return dz*dz+dx*dx;
}
bool Equal(const gpg::Vector3& a,const gpg::Vector3& b) {
    return draw::CompareVectorBytes(a,b)==0;
}
void Collect(const Sim& sim,const ResourceDeposit& deposit,SpatialDB::Results& out) {
    if (!sim.mOccupancy || !sim.mOccupancy->db) throw std::logic_error("missing skirmish spatial database");
    sim.mOccupancy->db->Query(SpatialArea::FromRect(deposit.area),0x100,out);
}
} // namespace

IResources::List AiSkirmishStrategicManager::LocalDeposits(const gpg::Vector3& p,float radius) const {
    auto* sim=mBrain->mSim;
    if (!sim || !sim->mGraphs || !sim->mResources) throw std::logic_error("missing scenario deposits or markers");
    auto nearby=sim->mGraphs->Markers(MARKERTYPE_BaseMarker);
    auto expansions=sim->mGraphs->Markers(MARKERTYPE_ExpansionArea);
    nearby.reserve(nearby.size()+expansions.size());
    nearby.insert(nearby.end(),expansions.begin(),expansions.end());
    auto same=std::find_if(nearby.begin(),nearby.end(),[&](const AiMarker& m) { return Equal(m.mPosition,p); });
    if (same!=nearby.end()) nearby.erase(same);

    auto* initial=FindBase("INITIAL");
    auto* grids=sim->mPathGrids;
    const PathGrid* grid=grids && !grids->regions.empty() ? grids->regions.front():nullptr;
    IResources::List result;
    for (auto& deposit:sim->mResources->Deposits()) {
        auto& a=deposit.area;
        float x=float(int(unsigned(a.x0)+a.x1))*.5f;
        float z=float(int(unsigned(a.y0)+a.y1))*.5f;
        float d=DistanceTo(p,x,z);
        if (!Connected(grid,p,x,z) || !(d<=radius*radius)) continue;
        bool claimed=false;
        for (auto& marker:nearby) {
            // The threshold is already compared as a squared distance in
            // the original. Even INITIAL uses its radius without squaring.
            float threshold=initial && Equal(marker.mPosition,initial->mPosition)
                ? initial->mState->mRadius:100.f;
            float other=DistanceTo(marker.mPosition,x,z);
            if (other<threshold && other<d && Connected(grid,marker.mPosition,x,z)) {
                claimed=true;
                break;
            }
        }
        if (!claimed) result.push_back(deposit);
    }
    return result;
}

void AiSkirmishBase::ScanMassPoints() {
    auto& s=*mState;
    auto* strategy=s.mBrain ? s.mBrain->GetStrategicManager():nullptr;
    if (!strategy || !s.mBrain->mArmy) throw std::logic_error("missing skirmish base owner");
    auto& army=*s.mBrain->mArmy;
    for (auto& deposit:strategy->LocalDeposits(mPosition,s.mRadius)) {
        s.mMassPoints.push_back(deposit);
        gpg::fastvector_n<SpatialEntry*,10> hits;
        Collect(*s.mBrain->mSim,deposit,hits);
        for (auto* e:hits) {
            auto* unit=e->Owner() ? e->Owner()->AsUnit():nullptr;
            if (!unit) continue;
            auto& extractors=s.Rules().LookupCategory("MASSEXTRACTION");
            if (unit->IsDead()) continue;
            unsigned index=unit->mArmy ? unit->mArmy->mConstant.mIndex:~0u;
            if (index!=army.mConstant.mIndex) continue;
            auto* bp=unit->GetUnitBlueprint();
            if (!bp || !extractors.mSet.Contains(bp->mBlueprintOrdinal)) continue;
            ++s.mMassBuilt;
            unit->mSkirmishBase=this;
            ++s.mUnitCounts[bp->mBlueprintId];
            break;
        }
    }
}

void AiSkirmishBase::RefreshMassPoints() {
    auto& s=*mState;
    auto& extractors=s.Rules().LookupCategory("MASSEXTRACTION");
    auto* owner=s.mBrain->mArmy;
    if (!owner) throw std::logic_error("missing skirmish base army");
    unsigned own=0;
    s.mMassAllied=0;
    for (auto& deposit:s.mMassPoints) {
        gpg::fastvector_n<SpatialEntry*,20> hits;
        Collect(*s.mBrain->mSim,deposit,hits);
        for (auto* e:hits) {
            auto* unit=e->Owner() ? e->Owner()->AsUnit():nullptr;
            auto* bp=unit ? unit->GetUnitBlueprint():nullptr;
            if (!bp || !extractors.mSet.Contains(bp->mBlueprintOrdinal)) continue;
            if (unit->mArmy==owner) ++own;
            else if (owner->AllianceTo(unit->mArmy)==ALLIANCE_Ally) ++s.mMassAllied;
        }
    }
    s.mMassBuilt=own;
}
} // namespace Moho
