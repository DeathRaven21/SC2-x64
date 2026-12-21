#include "PlatoonNavigation.h"
#include "Platoon.h"
#include "PlatoonTransportTask.h"
#include "CommandPath.h"
#include "Sim.h"
#include "STIMap.h"
#include "UnitBlueprint.h"
#include <cstdlib>
#include <limits>
#include "AiAttacker.h"
#include "AiNavigator.h"
#include "CommandGroups.h"
#include "CommandQueue.h"
#include "NavigationAgent.h"
#include "Unit.h"
#include "UnitNavigation.h"

namespace Moho {
bool UnitCanPathTo(const Unit& unit,int x,int z) {
    if (unit.mUnknown9AF) return true;
    auto* agent=unit.mNavigationAgent;
    if (x<0 || z<0 || !agent) return false;
    auto* regions=AgentRegions(*agent);
    if (!regions) return false;
    auto start=agent->mCell;
    SOCellPos goal{std::int16_t(x),std::int16_t(z)};
    return SamePathRegion(*regions,start,goal);
}

void CSquad::Stop() {
    for (auto* member:mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead()) continue;
        if (unit->mCommandQueue) unit->mCommandQueue->Clear();
        if (unit->mAttacker) unit->mAttacker->ClearTarget();
        if (unit->mNavigator) unit->mNavigator->AbortMove(false);
    }
}

std::string CPlatoon::MovementLayer() {
    auto snapshot=Units();
    mTextD8="Air";
    for (auto* member:snapshot.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead()) continue;
        switch (unit->mUnitVariable.mMovement) {
        case RULEUMT_AmphibiousFloating:case RULEUMT_Hover:case RULEUMT_Amphibious:
            mTextD8="Amphibious";
            break;
        case RULEUMT_Water:case RULEUMT_SurfacingSub:
            return mTextD8="Water";
        case RULEUMT_Biped:case RULEUMT_Land:
            return mTextD8="Land";
        default: break;
        }
    }
    return mTextD8;
}

gpg::Vector3 WorldSurfacePoint(const STIMap& map,SOCellPos cell) {
    return {float(cell.x),TransportSurface(map,cell.x,cell.z),float(cell.z)};
}

bool FindWaterCell(const Sim& sim,SOCellPos& cell,int span) {
    if (!sim.mWaterChecks || PathWater(sim,cell.x,cell.z)) return true;
    auto origin=cell;
    int half=span/2;
    int best=std::numeric_limits<int>::max();
    // Keep the first match at the shortest Manhattan distance. The last
    // sample in each row is half - 2 relative to the original center.
    for (int z=-half;z<half;z+=2) for (int x=-half;x<half;x+=2) {
        SOCellPos p{std::int16_t(origin.x+x),std::int16_t(origin.z+z)};
        if (!PathWater(sim,p.x,p.z)) continue;
        int distance=std::abs(p.x-origin.x)+std::abs(p.z-origin.z);
        if (distance<best) {
            best=distance;
            cell=p;
        }
    }
    return best!=std::numeric_limits<int>::max();
}

float CPlatoon::MaxRange() const {
    float result=0.f;
    for (auto* squad:mSquads) {
        if (!squad || squad->mMembers.empty()) continue;
        auto value=squad->MaxRange();
        if (value>result) result=value;
    }
    return result;
}
float CPlatoon::MinRange() const {
    float result=-1.f;
    for (auto* squad:mSquads) {
        if (!squad || squad->mMembers.empty()) continue;
        auto value=squad->MinRange();
        if (value>0 && (result<0 || result>value)) result=value;
    }
    return result;
}
std::int16_t CPlatoon::Threat(EThreatType type) const {
    auto units=Units();
    std::uint16_t sum=0;
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead()) continue;
        auto& defense=unit->GetUnitBlueprint()->mDefense;
        switch (type) {
        case THREATTYPE_Overall:
            sum+=std::uint16_t(defense.mAirThreatLevel);
            sum+=std::uint16_t(defense.mSurfaceThreatLevel);
            [[fallthrough]];
        case THREATTYPE_Economy:
            sum+=std::uint16_t(defense.mEconomyThreatLevel);
            break;
        case THREATTYPE_Naval:case THREATTYPE_Land:case THREATTYPE_AntiSurface:
            sum+=std::uint16_t(defense.mSurfaceThreatLevel);
            break;
        case THREATTYPE_Air:case THREATTYPE_AntiAir:
            sum+=std::uint16_t(defense.mAirThreatLevel);
            break;
        default: break;
        }
    }
    return std::int16_t(sum);
}
} // namespace Moho
