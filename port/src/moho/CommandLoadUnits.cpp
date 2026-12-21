#include "CommandLoadUnits.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "CommandPath.h"
#include "CommandQueue.h"
#include "CommandTaskActions.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "GameSort.h"
#include "NavigationGoal.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
constexpr auto loading=1LL<<UNITSTATE_TransportLoading;
constexpr auto holding=1LL<<UNITSTATE_HoldingPattern;
constexpr int timeout=300;

float Mass(Unit& u) {
    const auto& b=*u.GetUnitBlueprint();
    return b.mAverageDensity*b.mSizeZ*b.mSizeY*b.mSizeX;
}
bool Coordinated(Unit& u) {
    return u.HasState(UNITSTATE_AssistMoving) || u.HasState(UNITSTATE_Ferrying);
}
bool ChangedPosition(Unit& u) {
    return draw::CompareVectorBytes(u.GetPosition(),u.mVariable.mTransform44.position)!=0;
}
CUnitCommand* Front(Unit& u) {
    return u.mCommandQueue?u.mCommandQueue->Front():nullptr;
}
} // namespace

CUnitLoadUnits::Candidate::Candidate(Unit& u,float d):unit(&u),distanceSquared(d) {}

bool CUnitLoadUnits::Candidate::operator<(const Candidate& other) const {
    float a=Mass(*unit.Get()),b=Mass(*other.unit.Get());
    return a==b ? distanceSquared<other.distanceSquared : a>b;
}

CUnitLoadUnits::CUnitLoadUnits(CCommandTask& parent,const UnitSet& passengers)
    : CCommandTask(parent),mRemaining(passengers),mTeleporter(mUnit->mTransport->IsTeleporter()) {
    if (auto* db=mUnit->mSim->mEntities) mRemaining.MoveToTailOf(&db->mEntitySets);
    mUnit->mUnitVariable.mUnknown20|=loading;
    mUnit->mTransport->ResetPickup();
    Plan();
}

CUnitLoadUnits::~CUnitLoadUnits() {
    if (mUnit) {
        CallEntityMethod(*mUnit,"OnStopTransportLoading");
        ReleaseCommandArea(*mUnit);
        mUnit->mUnitVariable.mUnknown20&=~loading;
        if (auto* transport=mUnit->mTransport) {
            transport->ClearWaiting();
            if (!mComplete) {
                CallEntityMethod(*mUnit,"OnTransportAborted");
                for (const auto& candidate:mSelected) {
                    auto* u=candidate.unit.Get();
                    if (!u) continue;
                    if (mTicks>timeout) transport->RemovePending(u,true);
                    if (u->mUnit77C.Get()!=mUnit) {
                        if (mTicks<=timeout) transport->RemovePending(u,true);
                        if (u->mNavigator) u->mNavigator->AbortMove(true);
                    }
                }
                transport->ResetPickup();
            }
        }
    }
    if (mResultOut) *mResultOut=mComplete ? AIRESULT_Success : AIRESULT_Fail;
}

void CUnitLoadUnits::Plan() {
    auto& carrier=*mUnit;
    auto& transport=*carrier.mTransport;
    mSelected.clear();
    mLoading=mTicks=0;
    mInitialCargo=int(transport.GetCargo(true).mMembers.size());
    mCenter={};
    for (auto* e:mRemaining.mMembers) {
        auto* u=e?e->AsUnit():nullptr;
        if (!u || u->IsDead() || u->IsDestroyed() || u->HasState(UNITSTATE_Attached) ||
            u->HasState(UNITSTATE_WaitingForTransport) || u->mUnit784.Get()) continue;
        auto type=u->mUnitVariable.mPathMove;
        if (type==PMT_Invalid || !PathConnected(*mSim,type,TruncatedCell(u->GetPosition()),
                                               TruncatedCell(carrier.GetPosition()))) continue;
        auto delta=carrier.GetPosition()-u->GetPosition();
        float d=delta.x*delta.x+delta.y*delta.y+delta.z*delta.z;
        // 0x6fd180 grows through 0x6fdb60. Link the inserted candidate
        // first, then copy the old range in increasing slot order.
        InsertWeakRecords<0x15555555u>(mSelected,mSelected.size(),1,Candidate(*u,d));
    }
    GameSort(mSelected.begin(),mSelected.end(),int(mSelected.size()));
    UnitSet boarding;
    bool full=false;
    for (auto it=mSelected.begin();it!=mSelected.end();) {
        auto& u=*it->unit.Get();
        if (!transport.CanStore(*u.GetUnitBlueprint())) {
            full=true;
            it=mSelected.erase(it);
            continue;
        }
        gpg::Vector3 position{},direction{};
        float height=0;
        transport.ReservePickup(u,position,direction,height);
        mCenter=mCenter+u.GetPosition();
        boarding.Insert(&u);
        mRemaining.Erase(&u);
        ++mLoading;
        ++it;
        if (transport.WaitingFormation()) transport.RemoveWaiting(&u);
    }
    if (full && !mTeleporter && !Coordinated(carrier) && !carrier.HasState(UNITSTATE_Guarding)) {
        if (auto* brain=carrier.mArmy->GetBrain()) CallEntityMethod(*brain,"OnTransportFull");
    }
    if (mLoading>0) {
        mCenter=mCenter*(1.f/float(mLoading));
        gpg::Rect2f excluded{};
        RequireCommandActions(mSim).AdjustDestination(carrier,mCenter,excluded,carrier.mArmy->Flag194(),false);
        SCoordsVec2 landing{mCenter.x,mCenter.z};
        ReserveCommandArea(carrier,carrier.GetFootprint()->Bounds(landing),false);
        transport.PlanLoading(boarding,landing);
        if (Coordinated(carrier)) {
            for (auto* e:boarding.mMembers) {
                auto& u=*e->AsUnit();
                u.mUnit784.Set(&carrier);
                if (!u.mNavigator) continue;
                if (carrier.HasState(UNITSTATE_Ferrying) && u.HasState(UNITSTATE_WaitForFerry) &&
                    !u.HasState(UNITSTATE_TransportLoading)) u.mNavigator->AbortMove(true);
                else u.mNavigator->NotifyReset();
            }
            mRemaining.mMembers.ResetStorage();
            mSelected.clear();
        } else if (carrier.HasUnitMotion() && ChangedPosition(carrier) && carrier.mNavigator) {
            carrier.mNavigator->AbortMove(true);
        }
    }
    if (!mRemaining.mMembers.empty() && !transport.WaitingFormation() && mTeleporter)
        transport.SetWaiting(mRemaining);
}

int CUnitLoadUnits::Execute() {
    auto& carrier=*mUnit;
    auto& transport=*carrier.mTransport;
    if (mTeleporter && !draw::CompareVectorBytes(transport.BeaconPosition(),{})) {
        gpg::LOG_Printf("No teleport destination set for this teleporter. Cancelling teleportation task.");
        return kTaskDone;
    }
    if (carrier.mVariable.mLayer==LAYER_Seabed || mLoading<=0) return kTaskDone;
    switch (mUnknown24) {
    case 0:
        if (!Coordinated(carrier)) {
            carrier.mUnitVariable.mUnknown20|=holding;
            auto* head=Front(carrier);
            for (auto* e:mRemaining.mMembers) {
                auto* u=e?e->AsUnit():nullptr;
                if (u && !u->IsDead() && !u->IsBeingBuilt() && !u->HasState(UNITSTATE_Attached) &&
                    !u->IsDestroyed() && Front(*u)!=head) return 1;
            }
            carrier.mUnitVariable.mUnknown20&=~holding;
        }
        ++mUnknown24;
        return kTaskAgain;
    case 1:
        if (carrier.HasUnitMotion() && carrier.GetUnitBlueprint()->mTransport.mMoveToPickupUnits) {
            if (!mTeleporter && carrier.mUnknown9AF) {
                CallEntityMethod(carrier,"OnTransportOrdered");
                auto d=carrier.GetPosition()-mCenter;
                if (carrier.mVariable.mLayer==LAYER_Air || carrier.HasState(UNITSTATE_AssistMoving) ||
                    float(draw::Sqrt(d.z*d.z+d.x*d.x))>carrier.GetUnitBlueprint()->mAI.mGuardScanRadius) {
                    NavigationGoal goal(FootprintCell(*carrier.GetFootprint(),mCenter));
                    goal.layer=LAYER_Land;
                    RequireCommandActions(mSim).MoveTo(*this,goal,nullptr,true);
                    carrier.mUnitMotion->SetHeading(transport.LoadHeading());
                }
            } else if (carrier.mNavigator && ChangedPosition(carrier)) {
                carrier.mNavigator->AbortMove(true);
            }
        }
        ++mUnknown24;
        return 1;
    case 2:
        transport.ActivatePending();
        CallEntityMethod(carrier,"OnStartTransportLoading");
        ++mUnknown24;
        return 1;
    case 3:
        ++mTicks;
        if (!transport.CountPending() || mTicks>timeout) {
            mRemaining=transport.Waiting();
            if (mRemaining.mMembers.empty() || !mTeleporter) {
                mComplete=mTicks<=timeout;
                return kTaskDone;
            }
            mUnknown24=0;
        }
        return 1;
    default: return 1;
    }
}

CCommandTask* CommandTaskFactory::LoadUnits(CCommandTask& parent,const CommandUnits& units) {
    if (!parent.mUnit || !parent.mUnit->mTransport) return nullptr;
    return new CUnitLoadUnits(parent,units);
}
} // namespace Moho
