#include "PlatoonTeleport.h"
#include "IssueCommand.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "PlatoonCapture.h"
#include "PlatoonTransport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
namespace {
using Vec=gpg::Vector3;

float DistanceXZ(const Vec& a,const Vec& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}
void Append(CUnitCommandList& list,const CUnitCommandList& orders) {
    for (const auto& p:orders) InsertWeak(list,list.size(),1,p);
}

bool UnloadAt(Sim& sim,Unit& gate,const Vec& point) {
    auto cell=TruncatedCell(point);
    if (!AdjustPathCell(sim,PMT_Land_Medium,cell,254,20)) return false;
    UnitSet selected;
    selected.Insert(&gate);
    SUnitCommand order(UNITCOMMAND_TransportUnloadUnits);
    order.mTarget={STITARGET_Position,{0xf0000000u},{float(cell.x),0,float(cell.z)}};
    UNIT_IssueCommand(sim,order,selected,false,UNIT_CanIssueCommand);
    return true;
}
} // namespace

EPathMoveType PlatoonPathMove(const CPlatoon& platoon) {
    auto members=platoon.Units();                                            // 0x842890
    auto type=PMT_Invalid;
    for (auto* entity:members.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (unit && !unit->IsDead() && unit->mUnitVariable.mPathMove<type)
            type=unit->mUnitVariable.mPathMove;
    }
    return type;
}

Vec PlatoonPosition(const CPlatoon& platoon) {
    auto members=platoon.Units();
    auto type=PlatoonPathMove(platoon);
    if (members.mMembers.empty()) return {};
    Vec mean{};
    for (auto* member:members.mMembers) {
        auto& p=static_cast<Unit*>(member)->GetPosition();
        mean.x+=p.x;mean.y+=p.y;mean.z+=p.z;
    }
    float scale=1.f/float(members.mMembers.size());
    mean.x*=scale;mean.y*=scale;mean.z*=scale;
    float best=-1;
    Vec position{};
    // Only the path type selection ignores dead members.
    for (auto* member:members.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (unit->mUnitVariable.mPathMove!=type) continue;
        auto& p=unit->GetPosition();
        float x=p.x-mean.x,y=p.y-mean.y,z=p.z-mean.z;
        float d=(z*z+y*y)+x*x;
        if (best<0 || best>d) {
            position=p;
            best=d;
        }
    }
    return position;
}

void StopPlatoon(CPlatoon& platoon,ESquadClass kind) {
    if (kind==AllAssignedSquads) {
        for (auto* squad:platoon.mSquads)
            if (squad && squad->mClass!=SQUADCLASS_Unassigned) squad->Stop();
    } else if (auto* squad=platoon.GetSquad(kind)) squad->Stop();
}

CUnitCommandList LoadPlatoon(CPlatoon& platoon,Unit* carrier,ESquadClass kind) {
    CUnitCommandList result;
    UnitSet selected;
    for (int i=1;i<=5;++i) {
        if (kind!=AllAssignedSquads && kind!=i) continue;
        if (auto* squad=platoon.GetSquad(ESquadClass(i))) {
            auto members=squad->Units();
            for (auto* member:members.mMembers) selected.Insert(static_cast<Unit*>(member));
        }
    }
    if (carrier && !selected.mMembers.empty()) {
        selected.Insert(carrier);
        SUnitCommand order(UNITCOMMAND_TransportLoadUnits);
        order.mTarget={STITARGET_Entity,carrier->mConstant.mEntity,{}};
        if (auto* c=UNIT_IssueCommand(*platoon.mSim,order,selected,false,UNIT_CanIssueCommand))
            result.emplace_back(c);
    }
    return result;
}

PlatoonUseTeleportTask::PlatoonUseTeleportTask(PlatoonTask& parent,Vec goal,ESquadClass kind)
    : PlatoonTask(&parent),mGoal(goal),mSquad(kind) {
    mSaved12F=mPlatoon->mFlag12F;                                             // 0x904ea0
    mGate.Set(FindPlatoonTeleporter(*mPlatoon,goal));
    mPlatoon->mFlag12F=false;
}

PlatoonUseTeleportTask::~PlatoonUseTeleportTask() {
    if (!mPlatoon) return;
    mPlatoon->mFlag12F=mSaved12F;
    auto* gate=mGate.Get();
    if (!gate || gate->IsDead()) return;
    // During army teardown the owning platoon already dropped its squads
    // and controller. Appending to the army's retiring owners is unsafe.
    if (!mPlatoon->mController && mPlatoon->mSquads.empty()) return;
    UnitSet one;
    one.Insert(gate);
    auto& army=*mPlatoon->mArmy;
    auto* reset=army.MakePlatoon("","");
    auto* squad=reset->GetSquad(SQUADCLASS_Scout);
    if (!squad) squad=&reset->AddSquad(SQUADCLASS_Scout,"");
    army.RemoveFromPlatoon(one);
    squad->Add(*reset,one);
    reset->SetTaskType(ESKIRMISHPLATOONTASK_TeleporterReset);
}

int PlatoonUseTeleportTask::Execute() {
    auto* gate=mGate.Get();
    if (!gate || gate->IsDead()) return kTaskDone;
    switch (mPhase) {
    case 0:
        if (!(DistanceXZ(gate->GetPosition(),PlatoonPosition(*mPlatoon))<15625.f)) return kTaskDone;
        mPlatoon->Assign(*gate,SQUADCLASS_Scout);
        ++mPhase;
        return kTaskAgain;
    case 1:
        if (!mApproaching) {
            StopPlatoon(*mPlatoon,mSquad);
            auto position=gate->GetPosition();
            Append(mCommands,MovePlatoon(*mPlatoon,position,false,false,mSquad,true)); // 0x8441e0
            mApproaching=true;
            return 10;
        }
        PruneCommands();
        if (DistanceXZ(gate->GetPosition(),PlatoonPosition(*mPlatoon))>400.f) return 10;
        ++mPhase;
        return kTaskAgain;
    case 2:
        if (!UnloadAt(*mSim,*gate,mGoal)) return kTaskDone;
        ++mPhase;
        return 10;
    case 3:
        if (!mLoading) {
            Append(mCommands,LoadPlatoon(*mPlatoon,gate,mSquad));
            mLoading=true;
            return 10;
        }
        PruneCommands();
        return mCommands.empty()?kTaskDone:10;
    default: return 1;
    }
}

PlatoonTeleporterResetTask::PlatoonTeleporterResetTask(PlatoonTask& parent)
    : PlatoonTask(&parent),mGate(FirstLiveMember(*mPlatoon)) {}               // 0x9054a0

int PlatoonTeleporterResetTask::Execute() {
    auto* gate=mGate.Get();
    if (!gate || gate->IsDead()) return kTaskDone;
    if (mPhase!=0) return 1;
    auto ready=TeleporterReadyTick(*gate);
    auto tick=unsigned(mSim->mTick);
    if (ready>tick) return int(ready-tick+20);
    UnloadAt(*mSim,*gate,gate->GetPosition());
    if (auto* pool=mPlatoon->mArmy->FindPlatoon("ArmyPool")) mPlatoon->TransferTo(*pool);
    return kTaskDone;
}
} // namespace Moho
