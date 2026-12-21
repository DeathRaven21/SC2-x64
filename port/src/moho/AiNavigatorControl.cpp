#include "AiNavigator.h"
#include "CommandQueue.h"
#include "NavigationGoal.h"
#include "NavigationGroupRoute.h"
#include "NavigationSteer.h"
#include "PhysBody.h"
#include "Sim.h"
#include "SimLog.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "../gpg/FloatMath.h"
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
Vec Copy(Vec p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}
bool Reached(const NavigationAgent* agent) {
    return agent && agent->mUnknown28>=2 && agent->mUnknown28<=5;
}
bool Same(SOCellPos a,SOCellPos b) { return a.x==b.x && a.z==b.z; }
void Destination(Unit& unit,const Vec& point,bool tracked) {                  // 0x661ac0
    ELayer layer=unit.GetUnitBlueprint()->mAir.mCanFly ? LAYER_Air :
        tracked ? LAYER_None:unit.mVariable.mLayer;
    unit.mUnitMotion->SetDestination(point,{},layer);
}
} // namespace

bool CAiNavigatorImpl::MakeIdle() {
    if (mStatus==AINAVSTATUS_Idle) return false;
    mStatus=AINAVSTATUS_Idle;
    return true;
}

void CAiNavigatorImpl::AbortMove(bool abort) {
    auto* agent=mUnit->mNavigationAgent;
    if (mStatus==AINAVSTATUS_Idle && (!agent || (agent->mUnknown28>1 && agent->mUnknown28!=4)))
        return;
    SetSpeedThroughGoal(false);
    if (agent) StopNavigationAgent(*agent,false,abort);
    if (auto* motion=mUnit->mUnitMotion) motion->HoldPosition();
    Notify(AINAVEVENT_Aborted);
    MakeIdle();
}

Vec CAiNavigatorLand::CurrentGoal() const {
    return Copy(mStatus==AINAVSTATUS_Idle ? mUnit->GetPosition():mGoal);
}
bool CAiNavigatorLand::ReachedGoal() const {
    return Reached(mUnit->mNavigationAgent);
}
bool CAiNavigatorLand::MakeIdle() {
    if (mUnit->mSim)
        SIM_Log(*mUnit->mSim,"  0x%08x->CAiNavigatorLand::NavigatorMakeIdle()\n",mUnit->GetId().value);
    bool changed=CAiNavigatorImpl::MakeIdle();
    mTracked.Set(nullptr);
    return changed;
}
bool CAiNavigatorLand::CheckArrival() {
    if (mStatus==AINAVSTATUS_Idle) return true;
    auto* agent=mUnit->mNavigationAgent;
    if (!Same(mGoalCell,agent->mGoalCell)) {
        AbortMove(true);
        return true;
    }
    if (agent->mUnknown28<4) return false;
    if (auto* motion=mUnit->mUnitMotion) motion->HoldPosition();
    Notify(Reached(agent) ? AINAVEVENT_Succeeded:AINAVEVENT_Failed);
    MakeIdle();
    return true;
}

Vec CAiNavigatorAir::CurrentGoal() const {
    return Copy(mStatus==AINAVSTATUS_Steering ? mGoal:mUnit->GetPosition());
}
bool CAiNavigatorAir::ReachedGoal() const {
    auto& fp=*mUnit->GetFootprint();
    return Same(FootprintCell(fp,mUnit->GetPosition()),FootprintCell(fp,mRequested));
}

void CAiNavigatorAir::Track(Entity* entity) {
    if (entity) SetGoalXYZ(entity->mVariable.mTransform28.position,false);
    mTracked.Set(entity);
    RefreshTarget();
}

void CAiNavigatorAir::RefreshTarget() {
    if (auto* target=mTracked.Get()) {
        Destination(*mUnit,target->mVariable.mTransform28.position,true);
        mStatus=AINAVSTATUS_Steering;
    } else AbortMove(true);
}

SOCellPos CAiNavigatorAir::NearestGoalCell(const NavigationGoal& goal) const {
    auto from=FootprintCell(*mUnit->GetFootprint(),mUnit->GetPosition());
    auto r=goal.area;
    SOCellPos best{std::int16_t(r.x0),std::int16_t(r.y0)};
    float nearest=std::numeric_limits<float>::infinity();                     // 0x106e430
    // Scan the perimeter in increasing X, then Z. The first tie wins.
    for (int x=r.x0;x<r.x1;++x) for (int z=r.y0;z<r.y1;++z) {
        if (x!=r.x0 && x!=r.x1-1 && z!=r.y0 && z!=r.y1-1) continue;
        float dx=float(std::int16_t(from.x-std::int16_t(x)));
        float dz=float(std::int16_t(from.z-std::int16_t(z)));
        float distance=dx*dx+dz*dz;
        if (distance<nearest) {
            nearest=distance;
            best={std::int16_t(x),std::int16_t(z)};
        }
    }
    return best;
}

bool CAiNavigatorAir::SetGoal(const NavigationGoal& goal,bool force) {
    auto& fp=*mUnit->GetFootprint();
    auto cell=NearestGoalCell(goal);
    return SetGoalXYZ(cell.Center(*mUnit->mSim->mMap,fp.mOccupancyCaps,fp.mSizeX,fp.mSizeZ),force);
}

bool CAiNavigatorAir::SetGoalXZ(const Vector2f& point,bool force) {
    auto height=mUnit->mSim->mMap->TerrainHeight(point.x,point.y);
    return SetGoalXYZ({point.x,float(height),point.y},force);
}

bool CAiNavigatorAir::SetGoalXYZ(const Vec& point,bool) {
    if (mUnit->HasState(14)) return false;
    Destination(*mUnit,point,false);
    mUnknown84=false;
    mTracked.Set(nullptr);
    mRequested=mGoal=Copy(point);
    mStatus=AINAVSTATUS_Steering;
    if (auto* a=mUnit->mNavigationAgent) {
        SetSteeringGoal(*a,{mGoal.x,mGoal.z});
        if (auto g=a->mGroup.lock()) ActivateGroupRoute(*g);
    }
    return true;
}

bool CAiNavigatorAir::UpdateGoal(const Vec& point) { return SetGoalXYZ(point,false); }

void CAiNavigatorAir::AbortMove(bool abort) {
    if (IsIdle()) return;
    auto* motion=mUnit->mUnitMotion;
    auto& blueprint=*mUnit->GetUnitBlueprint();
    Vec stop;
    if (blueprint.mAir.mCanFly) stop=PredictPosition(mUnit,1.f);
    else {
        auto velocity=mUnit->GetVelocity();
        float speed=float(draw::Sqrt(velocity.z*velocity.z+velocity.y*velocity.y+
                                     velocity.x*velocity.x)*10);
        float distance=speed*speed/(2.f*blueprint.mPhysics.mMaxAcceleration);
        draw::Normalize(velocity);
        stop=mUnit->GetPosition()+velocity*distance;
    }
    motion->HoldPosition(&stop);
    mUnknown84=false;
    CAiNavigatorImpl::AbortMove(abort);
}

bool CAiNavigatorAir::CheckArrival() {
    if (mStatus==AINAVSTATUS_Idle) return true;
    auto* agent=mUnit->mNavigationAgent;
    CheckGoalDistance(*agent);
    if (agent->mUnknown28>=4) {
        if (auto* motion=mUnit->mUnitMotion) motion->HoldPosition();
        MakeIdle();
        Notify(Reached(agent) ? AINAVEVENT_Succeeded:AINAVEVENT_Failed);
        return true;
    }
    auto* queue=mUnit->mCommandQueue;
    if (!queue || !queue->Front()) AbortMove(true);
    return false;
}

int CAiNavigatorAir::Tick() {
    if (mStatus==AINAVSTATUS_Steering) CheckArrival();
    return 1;
}
} // namespace Moho
