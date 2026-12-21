#include "ResearchQueue.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include <algorithm>

namespace Moho {
CResearchQueue::~CResearchQueue() { Clear(); }

void CResearchQueue::Changed(int status) {
    mDirty=true;
    Notify(EResearchQueueStatus(status));
}

void CResearchQueue::Insert(CResearchCommand& command,int index) {
    auto& sim=*mArmy->GetSim();
    SIM_Log(sim,"CResearchQueue::InsertCommandToQueue, cmd=0x%08x\n",command.Id().value);
    auto id=command.Id().value;
    sim.mSync.Update(&id,4);
    command.Attach(mArmy,mCommands,index);
    Changed(0);
}

int CResearchQueue::FindId(ResearchCmdId id) const {
    for (unsigned i=0;i<mCommands.size();++i)
        if (auto* cmd=At(i);cmd && cmd->Id().value==id.value) return int(i);
    return -1;
}

void CResearchQueue::Append(CResearchCommand& cmd) {
    Insert(cmd,int(mCommands.size()));
}

void CResearchQueue::PopFront() {
    if (!mCommands.empty()) RemoveAt(0);
}

bool CResearchQueue::RemoveAt(unsigned index) {
    if (!index) CancelFront(); // Even an empty queue signals the attempt.
    if (index>=mCommands.size()) return false;
    if (auto* cmd=At(index)) cmd->Detach(mCommands);
    Changed(1);
    return true;
}

bool CResearchQueue::Remove(CResearchCommand& cmd) {
    for (unsigned i=0;i<mCommands.size();++i)
        if (At(i)==&cmd) return RemoveAt(i);
    return false;
}

void CResearchQueue::RotateFront() {
    if (mCommands.size()>1) RotateAt(0);
}

bool CResearchQueue::RotateAt(unsigned index) {
    if (index>=mCommands.size()) return false;
    // Repeated references use the first matching slot. Moving an entry does
    // not detach the command from its army or change the sync digest.
    auto* cmd=At(index);
    auto pos=std::find_if(mCommands.begin(),mCommands.end(),
                          [cmd](const auto& link) { return link.Get()==cmd; });
    mCommands.erase(pos);
    InsertWeak(mCommands,mCommands.size(),1,ScopedWeakPtr<CResearchCommand>(cmd));
    Changed(4);
    return true;
}

bool CResearchQueue::Rotate(CResearchCommand& cmd) {
    for (unsigned i=0;i<mCommands.size();++i)
        if (At(i)==&cmd) return RotateAt(i);
    return false;
}

void CResearchQueue::Clear() {
    Notify(EResearchQueueStatus(2));
    for (auto i=mCommands.size();i>0;--i)
        if (auto* cmd=mCommands[i-1].Get()) cmd->Detach(mCommands);
    mCommands.clear();
    mType=RESEARCHCOMMAND_None;
    mDirty=true;
}

void CResearchQueue::CancelFront() { Changed(3); }

void RESEARCH_IssueCommand(Sim& sim,const SResearchCommand& order,bool clear) {
    const auto index=unsigned(order.mUnknown04);
    if (index>=sim.mArmies.size() || !sim.mArmies[index] || !sim.mResearchCommands) return;
    auto* queue=sim.mArmies[index]->mResearchQueue;
    auto& db=*sim.mResearchCommands;
    if (queue && (queue->mCommands.size()<=500 || clear)) {
        auto* command=db.Create(order);
        if (clear) {
            // The observer sees this type during the clear. The queue then
            // resets the field before issuing the insert event.
            queue->mType=order.mType;
            queue->Clear();
        }
        queue->Append(*command);
    } else if (order.mId.Valid()) {
        db.Remove(order.mId);
    }
}
} // namespace Moho
