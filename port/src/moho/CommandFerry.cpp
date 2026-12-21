#include "CommandFerry.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "BoundsTree.h"
#include "CommandMove.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "DrawMath.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWarp.h"
#include <algorithm>

namespace Moho {
namespace {
constexpr auto ferrying=1LL<<UNITSTATE_Ferrying;
constexpr auto through=1LL<<UNITSTATE_ForceSpeedThrough;

CUnitCommand* Front(const Unit& unit) {
    return unit.mCommandQueue ? unit.mCommandQueue->Front():nullptr;
}

Unit* Beacon(const CUnitCommand& command) {                                     // 0x6dce40
    return command.mUnit.Get();
}

Unit* CreateBeacon(CUnitCommand& cmd,SimArmy& army,RUnitBlueprint& bp,
                   const gpg::Vector3& pos) {                                 // 0x7f3680
    VTransform pose{{1,0,0,0},pos};
    auto* spawn=army.GetSim()->mSpawn;
    if (!spawn) throw std::logic_error("ferry beacon requires a spawn service");
    cmd.mUnit.Set(spawn->ConstructUnit(SUnitCreationData(army,bp,pose,0,nullptr,true)));
    return cmd.mUnit.Get();
}

NavigationGoal Goal(Unit& unit,const gpg::Vector3& p) {
    return NavigationGoal(FootprintCell(*unit.GetFootprint(),p));
}

CUnitCommand* Clamped(const CUnitCommandList& route,int& index) {
    index=std::max(0,std::min(index,int(route.size())-1));
    return route.empty() ? nullptr:route[index].Get();
}
} // namespace

CCommandTask* CommandTaskFactory::Ferry(CCommandTask& parent,const gpg::Vector3& start) {
    return new CUnitFerryTask(parent,start);
}

CCommandTask* CommandTaskFactory::GuardFerry(CCommandTask& parent,Unit* guarded) {
    return new CUnitFerryTask(parent,*guarded);
}

CUnitFerryTask::CUnitFerryTask(CCommandTask& parent,const gpg::Vector3& start)
    : CCommandTask(parent),mParent(&parent),mStart(start) {
    mUnit->mUnitVariable.mUnknown20|=ferrying;
    mUnknown24=mUnit->mTransport->GetCargo(false).mMembers.empty() ? 4:1;
    auto* cmd=Front(*mUnit);
    if (!cmd) return;
    if (auto* beacon=Beacon(*cmd)) {
        mBeacon.Set(beacon);
        return;
    }
    auto name=mUnit->GetUnitBlueprint()->mAI.mBeaconName;
    if (name.empty()) return;
    auto* bp=mUnit->mSim->mRules->FindUnit(RResId(name.c_str()));
    if (!bp) return;
    mBeacon.Set(CreateBeacon(*cmd,*mUnit->mArmy,*bp,cmd->mTarget.Position(false)));
    CallEntityMethod(*mUnit,"OnFerryPointSet");
}

CUnitFerryTask::CUnitFerryTask(CCommandTask& parent,Unit& guarded)
    : CCommandTask(parent),mParent(&parent),mStart(guarded.GetPosition()),mGuarded(&guarded) {
    mUnit->mUnitVariable.mUnknown20|=ferrying;
    if (guarded.HasCategory("FACTORY") && guarded.mBuilder && !guarded.HasUnitMotion()) {
        mFactory.Set(&guarded);
    } else if (guarded.HasState(UNITSTATE_Ferrying)) {
        mFollowing=true;
        mFactory.Set(&guarded);
        while (mFactory.Get() && !mFactory.Get()->HasCategory("FACTORY"))
            mFactory.Set(mFactory.Get()->GuardTarget());
    } else if (guarded.HasCategory("FERRYBEACON")) {
        mFollowing=true;
        mBeacon.Set(&guarded);
        mStart=guarded.GetPosition();
    }
    CallEntityMethod(*mUnit,"OnFerryPointSet");
    mUnknown24=4;
}

CUnitFerryTask::~CUnitFerryTask() {
    if (!mUnit) return;
    if (mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
    mUnit->mUnitVariable.mUnknown20&=~(ferrying|through);
}

CommandUnits CUnitFerryTask::SelectPassengers() {
    CommandUnits selected;
    auto group=mUnit->mArmy->CollectUnits(mUnit->mSim->mRules->LookupCategory("LAND"));
    for (auto* e:group.mMembers) {
        auto* u=e ? e->AsUnit():nullptr;
        if (!u || u->IsDead() || u->IsDestroyed() || u->IsBeingBuilt() ||
            !u->HasState(UNITSTATE_WaitForFerry) || u->mUnit784.Get() ||
            u->HasState(UNITSTATE_WaitingForTransport) || u->HasState(UNITSTATE_Attached)) continue;
        if (!mUnit->HasCategory("CANTRANSPORTCOMMANDER") && u->HasCategory("COMMAND")) continue;
        if (!mUnit->mTransport->CanLoadUnit(u) ||
            !mUnit->mTransport->CanStore(*u->GetUnitBlueprint())) continue;
        auto* focus=u->mBuildTarget.Get();
        auto* target=focus ? focus->AsUnit():nullptr;
        if (!target) continue;
        if (target->HasCategory("FERRYBEACON") && mBeacon.Get()) {
            if (target==mBeacon.Get()) selected.Insert(u);
            continue;
        }
        if (!target->HasCategory("FACTORY") || mBeacon.Get() || target!=mFactory.Get()) continue;
        auto* leader=mGuarded.Get();
        if (mFollowing && leader && leader->mTransport->CanStore(*u->GetUnitBlueprint()) &&
            !leader->HasState(UNITSTATE_Moving)) continue;
        selected.Insert(u);
    }
    return selected;
}

bool CUnitFerryTask::FactoryPending() {
    auto* cmd=Front(*mFactory.Get());
    if (cmd && cmd->mVariable.mType==UNITCOMMAND_BuildFactory) {
        auto ref=gpg::REF_MakeDynamic(cmd->mConstant.mBlueprint);
        auto cast=gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<RUnitBlueprint>());
        if (mUnit->mTransport->CanLoad(static_cast<RUnitBlueprint*>(cast.mObj))) return true;
    }
    auto group=mUnit->mArmy->CollectUnits(mUnit->mSim->mRules->LookupCategory("LAND"));
    for (auto* e:group.mMembers) {
        auto* u=e ? e->AsUnit():nullptr;
        if (!u || u->IsDead() || u->IsDestroyed() || u->IsBeingBuilt() ||
            u->HasState(UNITSTATE_Attached) || u->mRelatedUnit.Get()!=mFactory.Get() ||
            !mUnit->mTransport->CanLoad(u->GetUnitBlueprint())) continue;
        auto* order=u->mCommandQueue ? u->mCommandQueue->Second():nullptr;
        if (order && order->mVariable.mType==UNITCOMMAND_TransportLoadUnits) return true;
    }
    return false;
}

bool CUnitFerryTask::PickUp() {
    auto passengers=SelectPassengers();
    if (!passengers.mMembers.empty()) {
        CommandTaskFactory{}.LoadUnits(*mParent,passengers);
        return true;
    }
    if (mFactory.Get() && FactoryPending()) return false;
    if (mUnit->mTransport->GetCargo(false).mMembers.empty()) return false;
    mIndex=mFactory.Get() ? 0:1;
    mUnknown24=1;
    return true;
}

CUnitCommandList CUnitFerryTask::Route() {
    CUnitCommandList result;
    if (mUnit->mCommandQueue) result=mUnit->mCommandQueue->mCommands;
    if (auto* factory=mFactory.Get()) {
        result=factory->mBuilder->Commands();
    } else if (mFollowing) {
        if (mBeacon.Get() && mGuarded.Get()==mBeacon.Get()) {
            auto group=mUnit->mArmy->CollectUnits(mUnit->mSim->mRules->LookupCategory("TRANSPORTATION"));
            for (auto* e:group.mMembers) {
                auto* u=e ? e->AsUnit():nullptr;
                if (!u || u->IsDead() || u->IsDestroyed() || u->IsBeingBuilt() ||
                    !u->HasState(UNITSTATE_Ferrying)) continue;
                auto* cmd=Front(*u);
                if (cmd && Beacon(*cmd)==mBeacon.Get()) {
                    result=u->mCommandQueue->mCommands;
                    break;
                }
            }
        } else if (auto* guarded=mGuarded.Get()) {
            result=guarded->mCommandQueue->mCommands;
        }
    }
    return result;
}

void CUnitFerryTask::Forward() {
    auto route=Route();
    if (mIndex>=0 && mIndex<int(route.size())-1) {
        auto* cmd=route[mIndex].Get();
        auto* next=route[mIndex+1].Get();
        if (!cmd || !next) mIndex=0;
        else if (next->mVariable.mType==(mFactory.Get() ? UNITCOMMAND_Move:UNITCOMMAND_Ferry)) {
            CreateMoveTask(*mParent,Goal(*mUnit,cmd->mTarget.Position(false)),cmd,false);
            ++mIndex;
            return;
        }
    }
    mUnknown24=2;
}

void CUnitFerryTask::Unload() {
    auto route=Route();
    if (auto* cmd=Clamped(route,mIndex))
        CommandTaskFactory{}.UnloadUnits(*mParent,Goal(*mUnit,cmd->mTarget.Position(false)),{},cmd);
    else mIndex=0;
    mUnknown24=3;
}

void CUnitFerryTask::Back() {
    if (mIndex>0) {
        --mIndex;
        auto route=Route();
        if (auto* cmd=Clamped(route,mIndex)) {
            auto goal=Goal(*mUnit,cmd->mTarget.Position(false));
            CreateMoveTask(*mParent,goal.PointFor(*mUnit),cmd,false);
            return;
        }
        mIndex=0;
    }
    mUnknown24=4;
}

void CUnitFerryTask::ReturnToStart() {
    const auto& pos=mUnit->GetPosition();
    float dx=pos.x-mStart.x,dz=pos.z-mStart.z;
    if (float(draw::Sqrt(dz*dz+dx*dx))>mUnit->GetUnitBlueprint()->mAir.mStartTurnDistance)
        CreateMoveTask(*mParent,Goal(*mUnit,mStart).PointFor(*mUnit),nullptr,true);
    mUnknown24=0;
}

int CUnitFerryTask::Execute() {
    if (mFollowing && !mBeacon.Get()) {
        auto* leader=mGuarded.Get();
        if (!leader || leader->IsDead() || !leader->HasState(UNITSTATE_Ferrying)) return kTaskDone;
    } else {
        auto* source=mFactory.Get() ? mFactory.Get():mBeacon.Get();
        if (!source || source->IsDead()) return kTaskDone;
    }
    if (auto* beacon=mBeacon.Get()) {
        if (auto* cmd=Front(*mUnit)) {
            auto target=cmd->mTarget.Position(false);
            const auto& p=beacon->GetPosition();
            float dx=target.x-p.x,dz=target.z-p.z;
            if (draw::Sqrt(dx*dx+dz*dz)>1.) {
                auto q=cmd->mTarget.Position(false);
                auto at=cmd->mTarget.Position(false);
                q.y=mUnit->mSim->mMap->SurfaceHeight(at.x,at.z);               // 0x6df6f0
                WarpUnitToPose(*beacon,VTransform{{1,0,0,0},q});
            }
            mStart=mBeacon.Get()->GetPosition();
        }
    }
    auto& flags=mUnit->mUnitVariable.mUnknown20;
    switch (mUnknown24) {
    case 0: flags&=~through; PickUp(); break;
    case 1: flags|=through; Forward(); break;
    case 2: flags&=~through; Unload(); break;
    case 3: flags|=through; Back(); break;
    case 4: flags&=~through; ReturnToStart(); break;
    }
    return 10;
}
} // namespace Moho
