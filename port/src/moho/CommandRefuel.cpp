#include "CommandRefuel.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandCarrierLand.h"
#include "CommandNavigation.h"
#include "CommandQueue.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "LuaVectorMath.h"
#include "NavigationGoal.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include <limits>

namespace Moho {
namespace {
constexpr auto refueling=1LL<<UNITSTATE_Refueling;
constexpr auto through=1LL<<UNITSTATE_ForceSpeedThrough;
constexpr auto noHeight=std::numeric_limits<float>::infinity();

bool Autonomous(const Unit& unit) {
    return unit.HasState(UNITSTATE_Patrolling) || unit.HasState(UNITSTATE_Guarding);
}
bool Serviced(const Unit& unit) {
    auto& hp=unit.mVariable.mUnknown1C;
    return unit.mUnitVariable.mUnknown2C[0]>.99f && hp[0]==hp[1];
}
} // namespace

CUnitRefuel::CUnitRefuel(CCommandTask& parent,Unit& platform)
    : CCommandTask(parent),mPlatform(&platform) {
    mUnit->mUnitVariable.mUnknown20|=refueling;
    UpdateCommandSpeed(*mUnit);
    mCarrier=platform.HasCategory("CARRIER");
    if (mUnit->mNavigator) mUnit->mNavigator->SetMoving(true);
}

CUnitRefuel::~CUnitRefuel() {
    if (mUnit) {
        mUnit->mUnitVariable.mUnknown20&=~(through|refueling);
        UpdateCommandSpeed(*mUnit);
        if (mUnit->mNavigator) mUnit->mNavigator->SetMoving(false);
        auto* platform=mPlatform.Get();
        if (mReserved) {
            if (auto* motion=mUnit->mUnitMotion) motion->mUnknown5C=noHeight;
            if (platform && !platform->IsDead() && !mCarrier && platform->mTransport)
                platform->mTransport->RemovePending(mUnit,true);
        }
        if (platform && !platform->IsDead() && platform->HasCategory("CARRIER") &&
            platform->mTransport) platform->mTransport->ResetPickup();
    }
    // The parent always receives success, even if the platform disappeared.
    if (mResultOut) *mResultOut=AIRESULT_Success;
}

int CUnitRefuel::Approach(Unit& platform,bool passThrough) {
    auto* nav=mUnit->mNavigator;
    if (!nav) return kTaskDone;
    NavigationGoal goal(FootprintCell(*mUnit->GetFootprint(),platform.GetPosition()));
    if (passThrough) {
        mUnit->mUnitVariable.mUnknown20|=through;
        nav->SetSpeedThroughGoal(true);
    }
    nav->SetGoal(goal,false);
    return passThrough ? 10:kTaskDone;
}

int CUnitRefuel::Depart(Unit& platform) {
    mUnit->mUnitVariable.mUnknown20&=~refueling;
    if (Autonomous(*mUnit)) return kTaskDone;
    auto* q=mUnit->mCommandQueue;
    // A carrier waits for other refueling members even on the last order.
    if (q && (mCarrier || q->Second())) {
        if (auto* cmd=q->Front()) {
            for (auto* entity:cmd->mUnits.mMembers) {
                auto* u=entity ? entity->AsUnit():nullptr;
                if (u && u->mUnknown9AF &&
                    !u->HasCategory(mCarrier ? "CARRIER":"AIRSTAGINGPLATFORM") &&
                    u->HasState(UNITSTATE_Refueling)) return Approach(platform,true);
            }
        }
    }
    return Approach(platform,false);
}

int CUnitRefuel::Execute() {
    auto* platform=mPlatform.Get();
    if (!mUnit || mUnit->IsDead() || !platform || platform->IsDead() ||
        platform->HasState(UNITSTATE_MovingUp) || platform->HasState(UNITSTATE_MovingDown) ||
        !platform->IsIdle() || !platform->mTransport) return kTaskDone;
    auto& transport=*platform->mTransport;
    if (platform->mVariable.mLayer==LAYER_Seabed || platform->mVariable.mLayer==LAYER_Sub) {
        if (mUnit->HasState(UNITSTATE_Attached)) transport.Detach(mUnit);
        return kTaskDone;
    }
    auto* motion=mUnit->mUnitMotion;
    if (!mUnknown24) {
        bool ready=mCarrier ? transport.CanStore(*mUnit->GetUnitBlueprint()):
                              transport.Reserve(*mUnit,-1);
        if (!ready) return Autonomous(*mUnit) ? kTaskDone:Approach(*platform,true);
        mUnit->mUnitVariable.mUnknown20&=~through;
        if (mCarrier) CreateCarrierLand(*this,platform);
        else transport.ActivatePending();
        ++mUnknown24;
        mReserved=true;
        return kTaskAgain;
    }
    if (mCarrier) {
        if (mUnknown24==1) {
            if (!mUnit->HasState(UNITSTATE_Attached) || !motion) return kTaskDone;
            if (!Serviced(*mUnit)) return 10;
            auto pose=transport.LaunchFromStorage(*mUnit);
            mUnit->SetPending(pose,1.f);
            mUnit->ApplyPending();
            mUnit->ApplyPending(); // synchronize previous and current poses at launch
            auto velocity=draw::RotateZ(pose.rotation)*mUnit->GetUnitBlueprint()->mAir.mMaxAirspeed;
            motion->SetLaunch(pose.rotation,velocity);
            ++mUnknown24;
        } else if (mUnknown24==2) return Depart(*platform);
        return 1;
    }
    switch (mUnknown24) {
    case 1: {
        auto point=transport.BoardingPoint(mUnit);
        auto direction=transport.BoardingDirection(mUnit);
        if (!motion || !HasCoordinates(point)) return kTaskDone;
        NavigationGoal goal(FootprintCell(*mUnit->GetFootprint(),point));
        goal.layer=LAYER_Land;
        RequireCommandActions(mSim).MoveTo(*this,goal,nullptr,false);
        motion->mUnknown5C=point.y;
        motion->SetHeading(direction);
        ++mUnknown24;
        return 1;
    }
    case 2: {
        if (!motion) return kTaskDone;
        auto direction=transport.BoardingDirection(mUnit);
        motion->SetHeading(direction);
        auto forward=draw::RotateZ(mUnit->GetTransform().rotation);
        float cosine=forward.x*direction.x+forward.z*direction.z+forward.y*direction.y;
        if (cosine>.95f || mUnit->mVariable.mLayer==LAYER_Land) {
            motion->SetHeading({});
            motion->mUnknown5C=noHeight;
            if (transport.Attach(*mUnit)) {
                ++mUnknown24;
                mReserved=false;
            }
        }
        return 1;
    }
    case 3:
        if (Serviced(*mUnit)) {
            transport.Detach(mUnit);
            NavigationGoal goal(FootprintCell(*mUnit->GetFootprint(),mUnit->GetPosition()));
            goal.layer=LAYER_Air;
            RequireCommandActions(mSim).MoveTo(*this,goal,nullptr,false);
            ++mUnknown24;
        }
        return 10;
    case 4:
        return Depart(*platform);
    default: return 1;
    }
}

CUnitRefuel* CreateRefuel(CCommandTask& parent,Unit* platform) {
    if (!platform || platform->IsDead() || platform->IsBeingBuilt() ||
        !platform->mTransport || !platform->mTransport->UseCommandGoal()) return nullptr;
    return new CUnitRefuel(parent,*platform);
}
CCommandTask* CommandTaskFactory::Refuel(CCommandTask& parent,Unit& platform) {
    return CreateRefuel(parent,&platform);
}
} // namespace Moho
