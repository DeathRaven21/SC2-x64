#include "UnitMotion.h"
#include "AnimTree.h"
#include "Sim.h"
#include "CommandTaskActions.h"
#include "EntityScript.h"
#include "RotationMath.h"
#include "SimLog.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Log.h"
#include <cmath>

namespace Moho {
namespace {
const char* Horizontal(HorizontalMotion m) {
    constexpr const char* names[]{"Cruise","Stopped"};                         // 0x1526ef8
    return unsigned(m)<2 ? names[unsigned(m)]:nullptr;
}
const char* Turn(TurnMotion m) {
    constexpr const char* names[]{"Straight","Turn","SharpTurn"};             // 0x1526f14
    return unsigned(m)<3 ? names[unsigned(m)]:nullptr;
}
const char* State(MotionState m) {
    constexpr const char* names[]{"None","Attached","Ballistic","Crashed"};   // 0x1526f20
    return unsigned(m)<4 ? names[unsigned(m)]:nullptr;
}
} // namespace

void RequestUnitAnimation(Unit& unit,const char* name,const char* detail) {
    if (!unit.mUnitAnimation || !name || !*name) return;
    if (unit.mSim && unit.mSim->mCommandActions)
        unit.mSim->mCommandActions->CostumeAnimation(*unit.mUnitAnimation,name,-1,detail,-1);
    else unit.mUnitAnimation->Dispatch(name,-1,detail,-1);
}

void CUnitMotion::SetHorizontalMotion(HorizontalMotion next) {
    if (mHorizontal==next) return;
    auto prior=mHorizontal;
    mHorizontal=next;
    RequestUnitAnimation(*mUnit,Horizontal(next));
    CallEntityMethod(*mUnit,"OnMotionHorzEventChange",Horizontal(next),Horizontal(prior));
    if (mHorizontal==HorizontalMotion::Stopped) mUnit->PlaceIntel();
}

void CUnitMotion::SetMoving(bool moving) {
    SetHorizontalMotion(moving ? HorizontalMotion::Cruise:HorizontalMotion::Stopped);
}

void CUnitMotion::SetTurnMotion(TurnMotion next) {
    if (mTurn==next) return;
    auto prior=mTurn;
    mTurn=next;
    RequestUnitAnimation(*mUnit,Turn(next==TurnMotion::SharpTurn ? TurnMotion::Turn:next));
    CallEntityMethod(*mUnit,"OnMotionTurnEventChange",Turn(next),Turn(prior));
}

void CUnitMotion::SetMotionState(MotionState next) {
    if (mState==next) return;
    auto prior=mState;
    mState=next;
    if (next==MotionState::Ballistic) RequestUnitAnimation(*mUnit,State(next));
    if (next==MotionState::Crashed)
        RequestUnitAnimation(*mUnit,mUnit->IsDead() ? "BallisticImpactDead":"BallisticImpactAlive");
    CallEntityMethod(*mUnit,"OnMotionStateChange",State(next),State(prior));
}

void CUnitMotion::Attach() {
    SetMotionState(MotionState::Attached);
    SetHorizontalMotion(HorizontalMotion::Stopped);
    SetVerticalMotion(VerticalMotion::Bottom);
    SetTurnMotion(TurnMotion::Straight);
}

void CUnitMotion::AdvanceLand(VTransform& pose) {
    bool moving=!mUnit->IsDead() && ApplyNavigation(pose);
    if (mUnknown90) ConformToTerrain(pose);
    SetMoving(moving);
}

bool MotionRotationValid(const Quaternionf& q) {
    auto square=[](float x) { return static_cast<long double>(x)*x; };
    return std::fabs(square(q.w)+square(q.x)+square(q.y)+square(q.z)-1)<.01f;
}

void CUnitMotion::SubmitPose(VTransform& pose,float interval) {
    draw::Normalize(pose.rotation);
    float scale=1.f/interval;
    auto p=pose.position;
    if (!HasCoordinates(p) || !MotionRotationValid(pose.rotation))
        gpg::LOG_Printf("Unit %s is attempting to move to an invalid coord",
                        mUnit->GetUnitBlueprint()->mBlueprintId.c_str());
    mUnit->SetPending(pose,scale);
    if (mUnit->mSim) SIM_Log(*mUnit->mSim,"  MoveTo(<%7.2f,%7.2f,%7.2f>)\n",p.x,p.y,p.z);
}
} // namespace Moho
