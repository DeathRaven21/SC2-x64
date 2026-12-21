#include "CommandAssistMove.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "GameRules.h"
#include "BoundsTree.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
constexpr auto assisting=1LL<<UNITSTATE_AssistMoving;

float Speed(const Unit& u) {
    const auto& bp=*u.GetUnitBlueprint();
    return bp.mAir.mCanFly ? bp.mAir.mMaxAirspeed:bp.mPhysics.mMaxSpeed;
}

double Distance(const gpg::Vector3& a,const gpg::Vector3& b) {
    float dx=a.x-b.x,dz=a.z-b.z;
    return draw::Sqrt(dx*dx+dz*dz);
}

CUnitCommand* Front(const Unit& u) {
    return u.mCommandQueue ? u.mCommandQueue->Front():nullptr;
}
} // namespace

CCommandTask* CommandTaskFactory::AssistMove(CCommandTask& parent,const NavigationGoal& goal) {
    return new CUnitAssistMoveTask(parent,goal);
}

CUnitAssistMoveTask::CUnitAssistMoveTask(CCommandTask& parent,const NavigationGoal& goal)
    : CCommandTask(parent),mParent(&parent),mGoal(goal) {
    auto* footprint=mUnit->GetFootprint();
    SOCellPos cell{std::int16_t(goal.area.x0),std::int16_t(goal.area.y0)};
    mCenter=cell.Center(*mSim->mMap,footprint->mOccupancyCaps,footprint->mSizeX,footprint->mSizeZ);
    mUnit->mUnitVariable.mUnknown20|=assisting;
    if (!mUnit->mTransport) mUnknown24=4;
}

CUnitAssistMoveTask::~CUnitAssistMoveTask() {
    if (!mUnit) return;
    mUnit->mUnitVariable.mUnknown20&=~assisting;
    auto* transport=mUnit->mTransport;
    if (!transport) return;
    auto cargo=transport->GetCargo(true);
    for (auto* e:cargo.mMembers) {
        auto* u=e ? e->AsUnit():nullptr;
        if (u && !u->IsDead() && u->mCommandQueue) u->mCommandQueue->Clear();
    }
    transport->PruneReservations();
}

bool CUnitAssistMoveTask::ShouldTransport(Unit& passenger) const {
    if (passenger.HasState(UNITSTATE_ProblemGettingToGoal)) return true;
    float speed=Speed(*mUnit);
    if (speed<.001f) return false;
    float walking=Speed(passenger);
    if (walking<.001f) return false;
    auto& p=passenger.GetPosition();
    float remaining=float(Distance(passenger.mNavigator->CurrentGoal(),p));
    float reciprocal=1.f/walking;
    double pickup=Distance(mUnit->GetPosition(),p);
    // The travel time retains the x87 square root until the final store.
    float travel=float((pickup+remaining)/speed+5.);
    float loading=4.f;
    if (mUnit->mVariable.mLayer!=LAYER_Air &&
        float(pickup)<=passenger.GetUnitBlueprint()->mAI.mGuardScanRadius)
        loading=reciprocal*float(pickup);
    return reciprocal*remaining>travel+loading;
}

CommandUnits CUnitAssistMoveTask::SelectPassengers() {
    auto* rules=mSim->mRules;
    auto* transport=mUnit->mTransport;
    mPathPending=false;
    auto mask=rules->LookupCategory("MOBILE")*rules->LookupCategory("LAND");
    auto group=mUnit->mArmy->CollectUnits(mask);
    CommandUnits selected;
    float best=0;
    gpg::Vector3 center{};
    for (auto* e:group.mMembers) {
        auto* u=e ? e->AsUnit():nullptr;
        if (!u || u->IsDead() || u->IsDestroyed() || u->IsBeingBuilt() || !u->mNavigator ||
            Front(*u)!=Front(*mUnit) || u->mUnit77C.Get() || u->mUnit784.Get() ||
            u->HasState(UNITSTATE_TransportLoading) || !transport->CanLoadUnit(u) ||
            !transport->CanLoad(u->GetUnitBlueprint())) continue;
        if (u->HasState(UNITSTATE_PathFinding)) { mPathPending=true;continue; }
        if (!ShouldTransport(*u)) continue;
        auto& p=u->GetPosition();
        float distance=float(Distance(u->mNavigator->CurrentGoal(),p));
        double score=distance-Distance(mUnit->GetPosition(),p)*.33f;
        if (score>best) { best=float(score);center=p; }
    }
    if (draw::CompareVectorBytes(center,{})) {
        auto radius=mUnit->GetUnitBlueprint()->mAI.mGuardScanRadius;
        // The second pass at 0x6bb180 revisits the original army set.
        // The checks above only decide which unit centers the search.
        for (auto* e:group.mMembers) {
            auto* u=e->AsUnit();
            if (u && Distance(u->GetPosition(),center)<radius) selected.Insert(u);
        }
    }
    return selected;
}

void CUnitAssistMoveTask::PickUp() {
    auto passengers=SelectPassengers();
    auto* transport=mUnit->mTransport;
    if (!passengers.mMembers.empty()) {
        transport->PruneReservations();
        CommandTaskFactory{}.LoadUnits(*mParent,passengers);
    } else if (mPathPending) mUnknown24=0;
    else mUnknown24=transport->GetCargo(false).mMembers.empty() ? 3:2;
}

void CUnitAssistMoveTask::Unload() {
    auto* order=Front(*mUnit);
    auto cargo=mUnit->mTransport->GetCargo(true);
    SOCellPos sum{};
    int count=0;
    for (auto* e:cargo.mMembers) {
        auto* u=e ? e->AsUnit():nullptr;
        if (!u || u->IsDead() || !order || Front(*u)!=order) continue;
        auto cell=CommandGoalCell(*order,*u);
        sum.x=std::int16_t(sum.x+cell.x);
        sum.z=std::int16_t(sum.z+cell.z);
        ++count;
    }
    if (count) {
        sum.x=std::int16_t(sum.x/count);
        sum.z=std::int16_t(sum.z/count);
    } else if (order) sum=CommandGoalCell(*order,*mUnit);
    CommandTaskFactory{}.UnloadUnits(*mParent,NavigationGoal(sum),{},nullptr);
    mUnknown24=0;
}

void CUnitAssistMoveTask::FinishMove() {
    CreateMoveTask(*mParent,mGoal,nullptr,false);
    mUnknown24=4;
}

int CUnitAssistMoveTask::Execute() {
    switch (mUnknown24) {
    case 0: mUnknown24=1;return 3;
    case 1: PickUp();break;
    case 2: Unload();break;
    case 3: FinishMove();break;
    case 4: return kTaskDone;
    }
    return 1;
}
} // namespace Moho
