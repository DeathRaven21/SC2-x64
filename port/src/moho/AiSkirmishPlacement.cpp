#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "AiSkirmishGlobalUtility.h"
#include "AiConstructionUtility.h"
#include "AiMarker.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "GameSort.h"
#include "PositionQuery.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SkirmishBlueprint.h"
#include "Unit.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
using Point=gpg::Vector3;
using Request=RAiSkirmishEngineerBlueprint;

bool Found(const Point& position) {
    return draw::CompareVectorBytes(position,{})!=0;
}

void AddFilters(PositionQuery& query,const Request& spec,Point origin,bool defense) {
    using Bound=PositionQuery::Bound;
    const auto radius=spec.mCategoryCheckRadius;
    if (radius>0.f) {
        auto& rules=*query.mBrain->mSim->mRules;
        if (spec.mCategoryCheckMaximum>=0) {
            auto filter=rules.ParseCategory(spec.mCategoryCheck.c_str());
            query.UnitCount(PositionQuery::Compare::Less,spec.mCategoryCheckMaximum,filter,radius,spec.mAlliance);
        }
        if (spec.mCategoryCheckMinimum>=0) {
            auto filter=rules.ParseCategory(spec.mCategoryCheck.c_str());
            query.UnitCount(PositionQuery::Compare::Greater,spec.mCategoryCheckMinimum-1,filter,radius,spec.mAlliance);
        }
    }
    if (spec.mNumThreatRings<=0) return;
    if (defense || spec.mThreatCheckType==ESKIRMISHTHREATCHECKTYPE_Destination) {
        query.ThreatAt(Bound::Maximum,spec.mThreatMaximum,spec.mThreatType,spec.mNumThreatRings);
        query.ThreatAt(Bound::Minimum,spec.mThreatMinimum,spec.mThreatType,spec.mNumThreatRings);
    } else if (spec.mThreatCheckType==ESKIRMISHTHREATCHECKTYPE_Route) {
        query.ThreatBetween(origin,Bound::Maximum,spec.mThreatMaximum,spec.mThreatType);
        query.ThreatBetween(origin,Bound::Minimum,spec.mThreatMinimum,spec.mThreatType);
    }
}

void Unsorted(const Request& spec) {
    gpg::LOG_Printf("AI DEBUG: Unsorted position query for PlatoonEngineerBuildTask - %s",spec.mBlueprintId.c_str());
}

float DistanceSq(const Point& p,const Point& a) {
    float dx=p.x-a.x,dz=p.z-a.z;
    return dx*dx+dz*dz;
}
} // namespace

Point AiSkirmishBase::FindBuildPosition(Unit& builder,const Request& spec,Point origin) {
    auto& brain=*mState->mBrain;
    auto& query=brain.NewPositionQuery();
    auto& sim=*brain.mSim;
    if (!sim.mSkirmish) return {};
    auto& global=*sim.mSkirmish;
    auto center=mPosition;
    switch (spec.mBuildLocation) {
    case SKIRMISHBUILDLOC_Base:
        global.CopyPositions(CachePositions(spec.mNumJumps,spec.mJumpSize),query.mCandidates);
        break;
    case SKIRMISHBUILDLOC_MassPoint:
        query.SetCandidates(global.mDepositPoints);
        break;
    case SKIRMISHBUILDLOC_NavalMarker: {
        if (!sim.mGraphs) return {};
        center=sim.mGraphs->Nearest(MARKERTYPE_NavalArea,mPosition);
        // 0x91eb04 tests the base origin even when the marker search failed.
        if (!Found(mPosition)) return {};
        auto index=global.CachePositions(center,spec.mNumJumps,spec.mJumpSize,true);
        global.CopyPositions(index,query.mCandidates);
        break;
    }
    default: return {};
    }

    AddFilters(query,spec,origin,false);
    auto* bp=sim.mConstruction ? sim.mConstruction->FindTemplate(spec.mUnitToBuild):nullptr;
    if (!bp || !brain.mArmy) return {};
    auto& army=*brain.mArmy;
    if (army.GetNoRushTicks()>0) {
        const auto center2=army.GetStartPosition();
        query.Within({center2.x,0,center2.y},army.mVariable.mUnknown170);
    }
    if (spec.mBuildLocation==SKIRMISHBUILDLOC_MassPoint) {
        query.Buildable(*bp,0);
        query.SortNearest(origin);
    } else {
        switch (spec.mBuildRelative) {
        case SKIRMISHBUILDREL_Closest:
            query.SortNearest(origin);
            if (unsigned(sim.mTick)<300) query.AvoidOrigin(origin,*bp);
            break;
        case SKIRMISHBUILDREL_CenterPoint: query.SortNearest(center); break;
        default: Unsorted(spec); break;
        }
        query.Buildable(*bp,spec.mBufferSize);
    }
    if (auto* pool=army.FindPlatoon("ArmyPool")) {
        UnitSet transports;
        auto& category=army.GetSim()->mRules->LookupCategory("TRANSPORTATION");
        pool->Select(SQUADCLASS_Unassigned,category,1000,transports);
        if (transports.mMembers.empty()) query.Reachable(origin,builder.mUnitVariable.mPathMove);
    }
    return query.First();
}

bool AiSkirmishBase::CanPlace(Unit& builder,const Request& spec) {
    return Found(FindBuildPosition(builder,spec,mPosition));
}

Point AiSkirmishStrategicManager::FindDefensePosition(const Request& spec,Point origin) {
    auto& points=mDefensivePoints;
    GameSort(points.begin(),points.end(),int(points.size()),[origin](const auto* a,const auto* b) {
        return DistanceSq(a->mPosition,origin)<DistanceSq(b->mPosition,origin);
    });
    auto& sim=*mBrain->mSim;
    auto* bp=sim.mConstruction ? sim.mConstruction->FindTemplate(spec.mUnitToBuild):nullptr;
    if (!bp || !sim.mSkirmish) return {};
    auto& global=*sim.mSkirmish;
    for (auto* point:points) {
        if (!point->mOccupied) continue;
        if (!spec.mUnitIds.empty()) {
            unsigned total=0;
            for (const auto& id:spec.mUnitIds) total+=unsigned(point->Count(id));
            if (spec.mUnitIdsMaximumCount>0 && int(total)>=spec.mUnitIdsMaximumCount) continue;
            if (spec.mUnitIdsMinimumCount>0 && int(total)<spec.mUnitIdsMinimumCount) continue;
        }
        auto& query=mBrain->NewPositionQuery();
        bool cached=false;
        for (const auto& s:point->mPositionSlots) {
            if (s.jumps!=spec.mNumJumps || s.step!=spec.mJumpSize) continue;
            cached=true;
            global.CopyPositions(s.index,query.mCandidates);
        }
        if (!cached) {
            auto slot=global.CachePositions(point->mPosition,spec.mNumJumps,spec.mJumpSize,false);
            auto& slots=point->mPositionSlots;
            InsertPositionSlots(slots,slots.size(),1,{spec.mNumJumps,spec.mJumpSize,slot});
            global.CopyPositions(slot,query.mCandidates);
        }
        AddFilters(query,spec,origin,true);
        query.Buildable(*bp,spec.mBuildLocation==SKIRMISHBUILDLOC_MassPoint ? 0:spec.mBufferSize);
        switch (spec.mBuildRelative) {
        case SKIRMISHBUILDREL_Closest: query.SortNearest(origin); break;
        case SKIRMISHBUILDREL_CenterPoint: query.SortNearest(point->mPosition); break;
        default: Unsorted(spec); break;
        }
        auto result=query.First();
        if (Found(result)) return result;
    }
    return {};
}

bool AiSkirmishStrategicManager::CanPlaceDefense(const Request& spec) {
    return !mBases.empty() && mBases.begin()->second &&
        Found(FindDefensePosition(spec,mBases.begin()->second->mPosition));
}
} // namespace Moho
