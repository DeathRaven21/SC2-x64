#include "CommandQueue.h"
#include "CommandCosts.h"
#include "CommandDispatch.h"
#include "CommandEdits.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho {
namespace {
bool Patrol(const CUnitCommand& c) {
    return c.mVariable.mType==UNITCOMMAND_Patrol || c.mVariable.mType==UNITCOMMAND_FormPatrol;
}
} // namespace

EUnitCommandType CurrentCommandType(const Unit& u) {
    if (auto* q=u.mCommandQueue) {
        if (auto* command=q->Front()) return command->mVariable.mType;
    }
    return UNITCOMMAND_None;
}

CUnitCommandQueue::~CUnitCommandQueue() { Clear(); }                           // 0x794c80

void CUnitCommandQueue::Changed(int status) {
    mDirty=true;
    Notify(EUnitCommandQueueStatus(status));
}

void CUnitCommandQueue::Insert(CUnitCommand& cmd,int index) {
    auto& sim=*mUnit->mSim;
    auto unitId=mUnit->GetId().value;
    auto id=unsigned(cmd.mConstant.mId);
    SIM_Log(sim,"InsertCommandToQueue, mUnit=0x%08x, cmd=0x%08x str[%s]\n",
            unitId,id,UnitCommandName(cmd.mVariable.mType));
    unitId=mUnit->GetId().value;
    sim.mSync.Update(&unitId,4);
    id=unsigned(cmd.mConstant.mId);
    sim.mSync.Update(&id,4);
    AttachCommand(cmd,mUnit,mCommands,index);
    auto* dispatch=mUnit->mAlternateQueue==this ? mUnit->mAlternateDispatch:mUnit->mDispatch;
    if (dispatch) dispatch->Wake();
    Changed(0);
}

void CUnitCommandQueue::Append(CUnitCommand& cmd) {
    unsigned index=unsigned(mCommands.size());
    if (index>1 && Patrol(cmd) && Front() && Patrol(*Front())) {
        // A patrol may have rotated since the last order. Insert before the
        // oldest sequence when that entry is no longer at the front.
        unsigned oldest=0,sequence=~0u;
        for (unsigned i=0;i<index;++i) {
            auto* item=At(i);
            if (item && item->mSequence<sequence) {
                oldest=i;
                sequence=item->mSequence;
            }
        }
        if (oldest) index=oldest;
    }
    Insert(cmd,int(index));
}

bool CUnitCommandQueue::MarksUnit() const {
    auto* first=Front();
    if (!first) return false;
    switch (first->mVariable.mType) {
    case UNITCOMMAND_BuildSiloNuke: case UNITCOMMAND_BuildSiloEMP:
    case UNITCOMMAND_BuildSiloAntiNuke: case UNITCOMMAND_BuildSiloRedirectNuke:
    case UNITCOMMAND_BuildFactory: case UNITCOMMAND_Reclaim:
    case UNITCOMMAND_Repair: case UNITCOMMAND_Capture: case UNITCOMMAND_TransportLoadUnits:
    case UNITCOMMAND_TransportReverseLoadUnits: case UNITCOMMAND_TransportUnloadUnits:
    case UNITCOMMAND_TransportUnloadSpecificUnits: case UNITCOMMAND_Upgrade:
        return true;
    default:
        return false;
    }
}

void CUnitCommandQueue::CancelFront() {
    if (MarksUnit() && mUnit) mUnit->mVariable.mUnknown116=true;
    Changed(3);
}
void CUnitCommandQueue::PopFront() {
    if (!mCommands.empty()) RemoveAt(0);
}
bool CUnitCommandQueue::RemoveAt(unsigned index) {
    // The first notification precedes the range check, even for an empty queue.
    if (!index) CancelFront();
    if (index>=mCommands.size()) return false;
    if (auto* cmd=At(index)) DetachCommand(*cmd,mUnit,mCommands);
    Changed(1);
    return true;
}
bool CUnitCommandQueue::Remove(CUnitCommand& cmd) {
    for (unsigned i=0;i<mCommands.size();++i) {
        if (At(i)!=&cmd) continue;
        if (cmd.mVariable.mType==UNITCOMMAND_Jump && mUnit->HasState(46)) return false;
        RefundCommand(mUnit,&cmd);
        return RemoveAt(i);
    }
    return false;
}

void CUnitCommandQueue::RotateFront() {
    if (mCommands.empty()) return;
    auto* cmd=Front();
    mCommands.erase(mCommands.begin());
    if (!cmd) return;
    if (cmd->mVariable.mType==UNITCOMMAND_BuildFactory || cmd->mVariable.mType==UNITCOMMAND_BuildMobile) {
        // The original erases first. A module upgrade is not requeued and
        // produces no rotation event. This check uses the raw category list.
        auto* target=cmd->mConstant.mBlueprint;
        auto* bp=target ? target->AsUnit():nullptr;
        if (!bp || std::find(bp->mCategories.begin(),bp->mCategories.end(),"UPGRADEMODULE")
                  !=bp->mCategories.end()) return;
        cmd->mVariable.mUnknown6C=cmd->mVariable.mUnknown68=-1;
        cmd->mDirty=true;
        cmd->mUnknown14B=false;
    }
    InsertWeak(mCommands,mCommands.size(),1,ScopedWeakPtr<CUnitCommand>(cmd));
    Changed(4);
}

bool CUnitCommandQueue::RotateAt(unsigned index) {
    if (index>=mCommands.size()) return false;
    auto* cmd=At(index);
    auto pos=std::find_if(mCommands.begin(),mCommands.end(),
                          [cmd](const auto& link){ return link.Get()==cmd; });
    mCommands.erase(pos);
    InsertWeak(mCommands,mCommands.size(),1,ScopedWeakPtr<CUnitCommand>(cmd));
    Changed(4);
    return true;
}
bool CUnitCommandQueue::Rotate(CUnitCommand& cmd) {
    for (unsigned i=0;i<mCommands.size();++i)
        if (At(i)==&cmd) return RotateAt(i);
    return false;
}

void CUnitCommandQueue::Clear() {
    if (MarksUnit() && mUnit) mUnit->mVariable.mUnknown116=true;
    Notify(EUnitCommandQueueStatus(2));
    for (auto i=mCommands.size();i>0;--i) {
        ScopedWeakPtr<CUnitCommand> link=mCommands[i-1];
        RefundCommand(mUnit,link.Get());
        if (auto* cmd=link.Get()) DetachCommand(*cmd,mUnit,mCommands);
    }
    mCommands.clear();
    mType=UNITCOMMAND_None;
    mDirty=true;
}

int CUnitCommandQueue::Remaining(unsigned index) const {
    auto* cmd=At(index);
    return cmd ? cmd->mVariable.mUnknown64:0;
}
void CUnitCommandQueue::SetRemaining(unsigned index,int count) {
    if (auto* cmd=At(index)) {
        cmd->mVariable.mUnknown64=count;
        cmd->mDirty=true;
        if (!count) {
            if (!index) CancelFront();
            else mUnit->mCommandQueue->RemoveAt(index);
        }
    }
    mDirty=true;
}

unsigned CUnitCommandQueue::CountFactoryOrders(unsigned& total) const {
    unsigned n=0;
    for (auto& link:mCommands) {
        auto* cmd=link.Get();
        if (cmd && cmd->mVariable.mType==UNITCOMMAND_BuildFactory) {
            total+=unsigned(cmd->mVariable.mUnknown64);
            ++n;
        }
    }
    return n;
}

void CUnitCommandQueue::Retarget(unsigned index,Entity* entity) {
    auto* cmd=At(index);
    if (!entity || entity->mVariable.mUnknown115 || !cmd) return;
    SetCommandTarget(*cmd,SCommandTarget(entity));
    mDirty=true;
}
} // namespace Moho
