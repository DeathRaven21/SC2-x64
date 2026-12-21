#include "UserCommandQueue.h"
#include <algorithm>

namespace Moho {
namespace {
using Link=ScopedWeakPtr<UserCommand>;
void Insert(UserCommandQueue::Entries& into,Link* pos,UserCommand* command) {
    Link value(command);
    into.InsertRange(pos,&value,&value+1);
}
} // namespace

void UserCommandQueue::Invalidate() {
    mDirty=true;
    mResult.ResetStorage();
}

void UserCommandQueue::Apply(const gpg::fastvector<int>& ids) {
    mReceived.resize(ids.size());
    for (unsigned i=0;i<ids.size();++i) mReceived[i].Set(mDatabase.Find(unsigned(ids[i])));
    Invalidate();
}

void UserCommandQueue::Apply(const gpg::fastvector<EntId>& ids) {
    mReceived.resize(ids.size());
    for (unsigned i=0;i<ids.size();++i) mReceived[i].Set(mDatabase.Find(ids[i].value));
    Invalidate();
}

void UserCommandQueue::Add(UserCommand& command,unsigned beat,unsigned reference) {
    mEdits.push_back({beat,Edit::Append,Link(&command),reference});
    command.AddUnit(beat,mOwner);
    Invalidate();
}

void UserCommandQueue::Clear(unsigned beat) {
    mEdits.clear();
    mEdits.push_back({beat,Edit::Clear,{}});
    Invalidate();
}

void UserCommandQueue::Remove(UserCommand& command,unsigned beat) {
    mEdits.push_back({beat,Edit::Remove,Link(&command)});
    command.RemoveUnit(beat,mOwner);
    Invalidate();
}

const UserCommandQueue::Entries& UserCommandQueue::Commands() {
    if (mEdits.empty()) return mReceived;
    if (!mDirty) return mResult;
    mDirty=false;
    mResult.ResetStorage();
    for (auto& entry:mReceived)
        if (auto* command=entry.Get()) Insert(mResult,mResult.end(),command);
    auto find=[&](UserCommand* value) {
        return std::find_if(mResult.begin(),mResult.end(),[=](auto& link){ return link.Get()==value; });
    };
    for (auto& edit:mEdits) {
        auto* command=edit.command.Get();
        switch (edit.kind) {
        case Edit::Clear:
            mResult.ResetStorage();
            break;
        case Edit::Append:
            if (!command) break;
            if (edit.reference>>24==0xff) Insert(mResult,mResult.end(),command);
            else if (auto* ref=mDatabase.Find(edit.reference)) {
                // 0xaa9c00..0xaa9c45 inserts the resolved reference before its
                // first occurrence, or at end if absent, including duplicates.
                Insert(mResult,find(ref),ref);
            }
            break;
        case Edit::Remove:
            if (command) {
                auto* it=find(command);
                if (it!=mResult.end()) mResult.EraseRange(it,it+1);
            }
            break;
        }
    }
    return mResult;
}

UserCommand* UserCommandQueue::First() {
    for (auto& value:Commands()) if (auto* c=value.Get()) return c;
    return nullptr;
}

UserCommand* UserCommandQueue::Last() {
    auto& list=Commands();
    for (auto i=list.size();i;--i) if (auto* c=list[i-1].Get()) return c;
    return nullptr;
}

bool UserCommandQueue::Contains(const UserCommand* command) {
    for (auto& value:Commands()) if (value.Get()==command) return true;
    return false;
}

void UserCommandQueue::Advance(unsigned beat) {
    while (!mEdits.empty() && int(mEdits.front().beat-beat)<=0) {
        mEdits.pop_front();
        mDirty=true;
    }
    if (mDirty) mResult.ResetStorage();
}
} // namespace Moho
