#include "UserResearch.h"
#include "UserResearchChange.h"
#include "SimDriver.h"
#include <algorithm>

namespace Moho {
void UserResearchCommand::EditArmy(unsigned beat,Edit::Kind kind,UserArmy& army) {
    if (mEdits.empty() || mEdits.back().beat!=beat || mEdits.back().kind!=kind)
        mEdits.emplace_back(beat,kind);
    mEdits.back().armies.try_emplace(&army,&army);
}

EResearchCommandType UserResearchCommand::Type() const {
    for (auto it=mEdits.rbegin();it!=mEdits.rend();++it)
        if (it->kind==Edit::Type) return it->type;
    return mVariable.mType;
}

ResearchCmdId UserResearchCommandDB::Allocate() {
    return mSource==0xff?ResearchCmdId{}:ResearchCmdId::Make(mSource,mIds.Allocate());
}

UserResearchCommand& UserResearchCommandDB::Create(const SSTIResearchCommandConstantData& data,
                                                    bool pending,unsigned beat) {
    auto p=mCommands.try_emplace(data.mId,data,pending,beat);                  // 0xad1af0
    // A repeated ID confirms a prediction and keeps its original constant data.
    if (!p.second) p.first->second.Confirm();
    return p.first->second;
}

UserResearchCommand* UserResearchCommandDB::Find(ResearchCmdId id) {
    auto it=mCommands.find(id);
    return it==mCommands.end()?nullptr:&it->second;
}

void UserResearchCommandDB::Remove(const std::vector<ResearchCmdId>& ids) {
    for (auto id:ids) {
        mCommands.erase(id);
        if (id.value>>24==mSource) mIds.Release(id.Index());
    }
}

void UserResearchCommandDB::Advance(unsigned beat) {
    for (auto it=mCommands.begin();it!=mCommands.end();) {
        auto& c=it->second;
        if (c.mPending && int(c.mBeat-beat)<=0) {                             // 0xacfa10
            it=mCommands.erase(it);
            continue;
        }
        while (!c.mEdits.empty() && int(c.mEdits.front().beat-beat)<=0) c.mEdits.pop_front();
        ++it;
    }
    mIds.Update();
}

void UserResearchQueue::Invalidate() {
    mDirty=true;
    mResult.ResetStorage();
}

void UserResearchQueue::Apply(UserResearchCommandDB& db,const std::vector<ResearchCmdId>& ids) {
    mReceived.resize(unsigned(ids.size()));
    for (unsigned i=0;i<ids.size();++i) mReceived[i].Set(db.Find(ids[i]));
    Invalidate();
}

void UserResearchQueue::Add(UserResearchCommand& cmd,unsigned beat) {
    mEdits.push_back({beat,Edit::Append,Link(&cmd)});
    cmd.EditArmy(beat,UserResearchCommand::Edit::AddArmy,mOwner);
    Invalidate();
}

void UserResearchQueue::Clear(unsigned beat) {
    mEdits.clear();
    mEdits.push_back({beat,Edit::Clear,{}});
    Invalidate();
}

void UserResearchQueue::Remove(UserResearchCommand& cmd,unsigned beat) {
    mEdits.push_back({beat,Edit::Remove,Link(&cmd)});
    cmd.EditArmy(beat,UserResearchCommand::Edit::RemoveArmy,mOwner);
    Invalidate();
}

const UserResearchQueue::Entries& UserResearchQueue::Commands() {
    if (mEdits.empty()) return mReceived;
    if (!mDirty) return mResult;
    mDirty=false;
    mResult.ResetStorage();
    auto append=[&](const Link& link) {
        if (link.Get()) mResult.InsertRange(mResult.end(),&link,&link+1);
    };
    for (auto& link:mReceived) append(link);
    for (auto& edit:mEdits) {
        if (edit.kind==Edit::Clear) mResult.ResetStorage();
        else if (edit.kind==Edit::Append) append(edit.command);
        else {
            auto* it=std::find_if(mResult.begin(),mResult.end(),[&](const Link& p) {
                return p.Get()==edit.command.Get();
            });
            if (it!=mResult.end()) mResult.EraseRange(it,it+1);
        }
    }
    return mResult;
}

UserResearchCommand* UserResearchQueue::First() {
    for (const auto& link:Commands()) if (auto* cmd=link.Get()) return cmd;
    return nullptr;
}

UserResearchCommand* UserResearchQueue::Last() {
    const auto& entries=Commands();
    for (auto i=entries.size();i;--i) if (auto* cmd=entries[i-1].Get()) return cmd;
    return nullptr;
}

void UserResearchQueue::Advance(unsigned beat) {
    while (!mEdits.empty() && int(mEdits.front().beat-beat)<=0) {
        mEdits.pop_front();
        mDirty=true;
    }
    if (mDirty) mResult.ResetStorage();
}

bool UserResearchQueue::Contains(const UserResearchCommand* command) {
    for (const auto& link:Commands()) if (link.Get()==command) return true;
    return false;
}

UserArmy::UserArmy(const UserArmyContext& player,const SSTIArmyConstantData& data)
    : mPlayer(&player) {
    mConstant=data;
}

UserArmy::~UserArmy() {
    // The quick and idle lists detach before the research map and queue.
    mQuickSelect.clear();                                                     // 0xaa4290
    mIdleEngineers.clear();
    mIdleFactories.clear();
    mIdleExperimentals.clear();
}

void UserArmy::InitializeResearch(const STIResearchDefinitions& definitions) {
    for (const auto& [id,definition]:definitions) {
        UserResearchState entry;
        entry.name=definition.mName;
        entry.flags=definition.mFlags;
        if (mResearch.size()>=0x4444443 && !mResearch.count(id))
            detail::CheckUserResearchSize(mResearch.size());
        mResearch.try_emplace(id,std::move(entry));
    }
}

void UserArmy::ApplyResearch(const ResearchChanges& changes,const UserArmy* focus,
                             void (*changed)(unsigned)) {
    if (this!=focus) return;
    for (const auto& [id,info]:changes) {
        auto* state=FindResearch(id);
        if (!state) continue;
        if (info.mWord0&2) {
            auto level=info.mWord4;
            if (level<state->costs.size()) {
                mResearchSpent-=state->costs[level];
                state->costs[level]=0;
            }
            if (level>state->count) state->count=level;
            ++state->completed;
        }
        state->flags=info.mWord0;
        if (changed) changed(id);
        UserResearchChange::Updates().Notify({*this,id});
    }
}

UserResearchState* UserArmy::FindResearch(unsigned id) {
    auto it=mResearch.find(id);
    return it==mResearch.end()?nullptr:&it->second;
}

void UserArmyContext::IssueResearch(CSimDriver& driver,unsigned index,SResearchCommand order,bool clear) {
    auto* army=Army(index);
    if (!army) return;
    order.mId=research.Allocate();
    if (!order.mId.Valid()) return;
    order.mUnknown04=int(index);
    auto beat=driver.IssueResearchCommand(order,clear);
    auto& command=research.Create(SSTIResearchCommandConstantData(order),true,beat);
    command.Apply(SSTIResearchCommandVariableData(order));
    if (clear) army->mResearchQueue.Clear(beat);
    army->mResearchQueue.Add(command,beat);
}
} // namespace Moho
