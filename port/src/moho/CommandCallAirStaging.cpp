#include "CommandCallAirStaging.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandQueue.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "NavigationGoal.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitMotion.h"
#include <limits>

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
constexpr auto waiting=1LL<<UNITSTATE_WaitingForTransport;
constexpr auto landing=1LL<<UNITSTATE_LandingOnPlatform;
constexpr auto through=1LL<<UNITSTATE_ForceSpeedThrough;
CUnitCommand* Current(Unit& unit) {
    return unit.mCommandQueue ? unit.mCommandQueue->Front():nullptr;
}
} // namespace

CUnitCallAirStagingPlatform::CUnitCallAirStagingPlatform(CCommandTask& parent,Unit& platform)
    : CCommandTask(parent),mPlatform(&platform) {
    mUnit->mUnitVariable.mUnknown20|=loading|landing;
}

CUnitCallAirStagingPlatform::~CUnitCallAirStagingPlatform() {
    if (mUnit) {
        mUnit->mUnitVariable.mUnknown20&=~(through|landing|loading|waiting);
        if (!mBoarded) {
            if (mUnit->mUnitMotion)
                mUnit->mUnitMotion->mUnknown5C=std::numeric_limits<float>::infinity();
            if (auto* live=mPlatform.Get();live && live->mTransport && !live->IsDead())
                live->mTransport->RemovePending(mUnit,true);
        }
    }
    if (mResultOut) *mResultOut=mBoarded ? AIRESULT_Success:AIRESULT_Fail;
}

int CUnitCallAirStagingPlatform::Execute() {
    auto* platform=mPlatform.Get();
    if (!mUnit || mUnit->IsDead() || !platform || platform->IsDead() ||
        platform->mVariable.mLayer==LAYER_Seabed || !platform->mTransport ||
        (mUnknown24 && !platform->HasState(UNITSTATE_TransportLoading))) return kTaskDone;
    auto& transport=*platform->mTransport;
    auto& state=mUnit->mUnitVariable.mUnknown20;
    auto goal=[&](gpg::Vector3 position) {
        return NavigationGoal(FootprintCell(*mUnit->GetFootprint(),position));
    };
    switch (mUnknown24) {
    case 0:
        if (!platform->HasState(UNITSTATE_TransportLoading) ||
            Current(*platform)!=Current(*mUnit)) return 10;
        ++mUnknown24;
        return 3;
    case 1:
        if (!transport.HasPending(mUnit)) {
            if (platform->HasCategory("CARRIER")) return kTaskDone;
            state|=through;
            auto approach=goal(platform->GetPosition());
            approach.layer=LAYER_Air;
            RequireCommandActions(mSim).MoveTo(*this,approach,nullptr,false);
            return 10;
        }
        state&=~through;
        if (transport.ActivePending(mUnit)) ++mUnknown24;
        return 1;
    case 2: {
        auto point=transport.BoardingPoint(mUnit);
        auto direction=transport.BoardingDirection(mUnit);
        if (!HasCoordinates(point) || !mUnit->mUnitMotion) return kTaskDone;
        auto approach=goal(point);
        approach.layer=LAYER_Land;
        RequireCommandActions(mSim).MoveTo(*this,approach,nullptr,false);
        ++mUnknown24;
        mUnit->mUnitMotion->mUnknown5C=point.y;
        mUnit->mUnitMotion->SetHeading(direction);
        return 1;
    }
    case 3:
        if (transport.Attach(*mUnit)) mBoarded=true;
        ++mUnknown24;
        state&=~landing;
        return 1;
    case 4: {
        // With another order queued, circle the platform while another
        // non-platform aircraft in this order is still on approach.
        auto* q=mUnit->mCommandQueue;
        auto* order=Current(*mUnit);
        if (!q || !q->Second() || !order) return kTaskDone;
        for (auto* entity:order->mUnits.mMembers) {
            auto* u=entity ? entity->AsUnit():nullptr;
            if (!u || !u->mUnknown9AF || u->HasCategory("AIRSTAGINGPLATFORM") ||
                !u->HasState(UNITSTATE_LandingOnPlatform)) continue;
            if (!mUnit->mNavigator) return kTaskDone;
            auto next=goal(platform->GetPosition());
            state|=through;
            mUnit->mNavigator->SetSpeedThroughGoal(true);
            mUnit->mNavigator->SetGoal(next,false);
            return 10;
        }
        return kTaskDone;
    }
    default: return 1;
    }
}

CUnitCallAirStagingPlatform* CreateCallAirStaging(CCommandTask& parent,Unit* platform) {
    if (!platform || platform->IsDead() || !platform->HasCategory("AIRSTAGINGPLATFORM"))
        return nullptr;
    return new CUnitCallAirStagingPlatform(parent,*platform);
}

CCommandTask* CommandTaskFactory::CallAirStaging(CCommandTask& parent,Unit& platform) {
    return CreateCallAirStaging(parent,&platform);
}
} // namespace Moho
