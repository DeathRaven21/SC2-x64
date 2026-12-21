#include "CommandCallLandTransport.h"
#include "AiTransport.h"
#include "CommandBoarding.h"
#include "CommandQueue.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "EntityScript.h"
#include "NavigationGoal.h"
#include "RotationMath.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include <algorithm>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
constexpr auto waiting=1LL<<UNITSTATE_WaitingForTransport;
constexpr auto teleporting=1LL<<UNITSTATE_Teleporting;
CUnitCommand* Current(Unit& unit) {
    return unit.mCommandQueue ? unit.mCommandQueue->Front():nullptr;
}
void StartBeam(Unit& passenger,const ScopedWeakPtr<Unit>& carrier,int bone) {  // 0x6cd600
    ScopedWeakPtr<Unit> alive(&passenger);
    auto callback=passenger.Get("OnStartTransportBeamUp");
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    const int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && passenger.Table().Push()) {
        auto* other=carrier.Get();
        if (!other || !other->Table().PushArgument(L).State()) lua_pushnil(L);
        lua_pushnumber(L,float(bone));
        lua_pcall(L,3,0,0);                                                   // 0x6cdca0
    }
    lua_settop(L,top);
}
void StopBeam(Unit& passenger) {
    CallEntityMethod(passenger,"OnStopTransportBeamUp");
    passenger.mUnitVariable.mUnknown20&=~teleporting;
}
} // namespace

CUnitCallLandTransport::CUnitCallLandTransport(CCommandTask& parent,Unit& carrier)
    : CCommandTask(parent),mCarrier(&carrier),mTime(3.f),
      mStart(VTransform::Load(carrier.GetTransform())),mEnd(VTransform::Load(carrier.GetTransform())) {
    mUnit->mUnitVariable.mUnknown20|=loading;
    if (mUnit->HasState(UNITSTATE_WaitForFerry)) mUnknown24=1;
}

CUnitCallLandTransport::~CUnitCallLandTransport() {
    if (mUnit) {
        if (mReserved) ReleaseCommandArea(*mUnit);
        mUnit->mUnitVariable.mUnknown20&=~(loading|waiting);
        if (!mBoarded) {
            if (mUnit->HasState(UNITSTATE_Teleporting)) StopBeam(*mUnit);
            if (mUnit->mUnitMotion && mTime<10.f) mUnit->mUnitMotion->Detach(*mUnit,false,false);
            if (auto* carrier=mCarrier.Get();carrier && carrier->mTransport && !carrier->IsDead())
                carrier->mTransport->RemovePending(mUnit,true);
        }
    }
    if (mResultOut) *mResultOut=mBoarded ? AIRESULT_Success:AIRESULT_Fail;
}

int CUnitCallLandTransport::Execute() {
    auto* carrier=mCarrier.Get();
    if (!mUnit || mUnit->IsDead() || !mUnit->mUnitMotion || !carrier || carrier->IsDead() ||
        !carrier->mTransport || (mUnknown24 && !carrier->HasState(UNITSTATE_TransportLoading)))
        return kTaskDone;
    auto& transport=*carrier->mTransport;
    switch (mUnknown24) {
    case 0:
        if (!carrier->HasState(UNITSTATE_TransportLoading) ||
            (Current(*carrier)!=Current(*mUnit) && !carrier->HasState(UNITSTATE_AssistMoving))) return 10;
        ++mUnknown24;
        return 3;
    case 1: {
        if (!transport.HasPending(mUnit)) return kTaskDone;
        mUnit->mUnitVariable.mUnknown20|=waiting;
        if (!transport.ActivePending(mUnit)) return 10;
        auto& fp=*carrier->GetFootprint();
        SOCellPos goal=FootprintCell(fp,carrier->GetPosition());
        bool hull=carrier->HasUnitMotion() && std::max(fp.mSizeX,fp.mSizeZ)>1;
        if (!(hull ? FindHullBoardingCell:FindBoardingCell)(*mUnit,*carrier,goal) ||
            !goal.IsValid()) return kTaskDone;
        auto& own=*mUnit->GetFootprint();
        auto center=own.Center(*mSim->mMap,goal);
        ReserveCommandArea(*mUnit,own.Bounds(SCoordsVec2{center.x,center.z}),false);
        mReserved=true;
        ++mUnknown24;
        RequireCommandActions(mSim).MoveTo(*this,NavigationGoal(goal),nullptr,false);
        return 10;
    }
    case 2:
        if (!transport.ActivePending(mUnit)) return 1;
        mUnit->mUnitMotion->SetHeading({});
        mUnit->mUnitMotion->mUnknown5C=std::numeric_limits<float>::infinity();
        mStart=VTransform::Load(mUnit->GetTransform());
        mEnd=VTransform::Load(transport.BoardingPose(mUnit));
        StartBeam(*mUnit,mCarrier,transport.ReservedBone(mUnit));
        mUnit->mUnitVariable.mUnknown20|=teleporting;
        ++mUnknown24;
        return 1;
    case 3:
        if (mTime>1.f) {
            // The three-tick task uses the same ten-tick cosine scale as
            // the other pickup animations. The destination follows the bone.
            float t=float(draw::Cosine((long double)mTime*3.14159274f*.1f)*.5L+.5L);
            mEnd=VTransform::Load(transport.BoardingPose(mUnit));
            mEnd.position.y-=mUnit->GetUnitBlueprint()->mSizeY;
            VTransform pose{draw::Slerp(mStart.rotation,mEnd.rotation,t),
                            mStart.position+(mEnd.position-mStart.position)*t};
            mUnit->SetPending(pose,1.f);
            mUnit->ApplyPending();
            mTime-=1.f;
            return 1;
        }
        StopBeam(*mUnit);
        if (auto* live=mCarrier.Get();live && live->mTransport)
            mBoarded=live->mTransport->Attach(*mUnit);
        return kTaskDone;
    default: return 1;
    }
}

CUnitCallLandTransport* CreateCallLandTransport(CCommandTask& parent,Unit* carrier) {
    if (!carrier || carrier->IsDead() || !carrier->mTransport) return nullptr;
    return new CUnitCallLandTransport(parent,*carrier);
}
CCommandTask* CommandTaskFactory::CallLandTransport(CCommandTask& parent,Unit& carrier) {
    return CreateCallLandTransport(parent,&carrier);
}
} // namespace Moho
