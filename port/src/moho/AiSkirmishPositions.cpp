#include "AiSkirmishGlobalUtility.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CAiBrain.h"
#include "CommandPath.h"
#include "EntityDB.h"
#include "GameRules.h"
#include "PositionList.h"
#include "Sim.h"
#include "SimResources.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <climits>
#include <cstdint>
#include <stdexcept>

namespace Moho {
namespace {
int Truncate(float n) { return n>=-0x1p31f && n<0x1p31f ? int(n):INT_MIN; }
float Offset(std::int64_t i,int step) {
    return float(std::int32_t(std::uint32_t(i)*std::uint32_t(step)));
}
}

AiSkirmishGlobalUtility::AiSkirmishGlobalUtility(Sim& sim) : mSim(&sim) {
    if (sim.mEntities) mWaiting.MoveToTailOf(&sim.mEntities->mEntitySets);
    if (!sim.mResources) return;
    const auto& deposits=sim.mResources->Deposits();
    mDepositPoints.reserve(deposits.size());
    for (const auto& d:deposits) {
        // The constructor snapshots both mass and hydrocarbon deposits.
        const auto& r=d.area;
        InsertPositions(mDepositPoints,mDepositPoints.size(),1,
                        {float(std::int32_t(unsigned(r.x0)+r.x1))*0.5f,0,
                         float(std::int32_t(unsigned(r.y0)+r.y1))*0.5f});
    }
}

std::unique_ptr<AiSkirmishGlobalUtility> AiSkirmishGlobalUtility::Create(Sim& sim) {
    return std::make_unique<AiSkirmishGlobalUtility>(sim);
}

bool AiSkirmishGlobalUtility::TryGrant(Unit& unit) {
    if (mLastGranted==mSim->mTick) {
        mWaiting.Insert(&unit);
        return false;
    }
    if (mWaiting.mMembers.size()) {
        // The first request from a new unit joins even when it would sort
        // ahead of the current head. Only a repeat request can advance it.
        if (mWaiting.Insert(&unit).second || *mWaiting.mMembers.begin()!=&unit) return false;
        mWaiting.Erase(&unit);
    }
    mLastGranted=mSim->mTick;
    return true;
}

bool AiSkirmishGlobalUtility::CopyPositions(unsigned slot,std::vector<gpg::Vector3>& out) const {
    out.clear();
    if (slot>=mPositions.size()) return false;
    AssignPositions(out,mPositions[slot].points);
    return true;
}

unsigned AiSkirmishGlobalUtility::CachePositions(gpg::Vector3 center,int jumps,int step,bool naval) {
    for (unsigned i=0;i<mPositions.size();++i) {
        const auto& c=mPositions[i];
        // A naval request may reuse an existing land grid, and vice versa.
        if (!draw::CompareVectorBytes(c.center,center) && c.jumps==jumps && c.step==step) return i;
    }
    SkirmishPositions entry;
    entry.center=center;
    entry.jumps=jumps;
    entry.step=step;
    if (jumps>=0) {
        std::size_t width=2*std::size_t(jumps)+1;
        if (width>entry.points.max_size()/width) throw std::length_error("skirmish position grid");
        entry.points.reserve(width*width);
    }
    auto& sim=*mSim;
    auto* bp=sim.mRules ? sim.mRules->FindUnit(RResId("uub0702")):nullptr;
    if (naval && sim.mRules) bp=sim.mRules->FindUnit(RResId("ucb0102"));
    if (bp && sim.mMap && sim.mOccupancy && sim.mResources) {
        const auto& r=sim.mMap->PlayableArea();
        const bool water=(bp->mPhysics.mBuildOnLayerCaps&8)!=0;
        for (std::int64_t i=-std::int64_t(jumps);i<=jumps;++i) {
            const float x=center.x+Offset(i,step);
            for (std::int64_t k=-std::int64_t(jumps);k<=jumps;++k) {
                const float z=Offset(k,step)+center.z;
                if (x-1<float(r.x0) || z-1<float(r.y0) ||
                    x+1>float(r.x1) || z+1>float(r.y1)) continue;
                const auto b=bp->SkirtBounds({x,z});
                if (!PathClearForBuild(sim,{Truncate(b.x0),Truncate(b.y0),Truncate(b.x1),
                                           Truncate(b.y1)},water)) continue;
                BuildSite site{};
                if (sim.mOccupancy->CanBuild(*bp,bp->mFootprint,{x,z},*sim.mResources,site))
                    InsertPositions(entry.points,entry.points.size(),1,{x,0,z});
            }
        }
    }
    InsertSkirmishPositions(mPositions,mPositions.size(),1,entry);
    return unsigned(mPositions.size()-1);
}

unsigned AiSkirmishBase::CachePositions(int jumps,int step) {
    auto& slots=mState->mPositionSlots;
    for (auto& s:slots)
        if (s.jumps==jumps && s.step==step) return s.index;
    auto& global=*mState->mBrain->mSim->mSkirmish;
    auto index=global.CachePositions(mPosition,jumps,step,false);
    InsertPositionSlots(slots,slots.size(),1,{jumps,step,index});
    // 0x91e97a returns the local slot only on a miss. A subsequent hit
    // returns the stored global index instead.
    return unsigned(slots.size()-1);
}
} // namespace Moho
