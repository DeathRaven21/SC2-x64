#include "CommandDB.h"
#include "Sim.h"
#include "STISnapshot.h"
#include "Unit.h"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace Moho {
namespace {
template<class T> void Append(std::vector<T>& out,const T& value) {
    if (out.size()==out.capacity())
        out.reserve(out.size()+std::max(std::size_t(1),out.size()/2));
    out.push_back(value);
}

void Publish(CUnitCommand& command,bool force,STISnapshotVectors& frame) {      // 0x7f44e0
    if (!force && !command.mDirty) return;
    command.mDirty=false;
    auto& members=command.mUnits.mMembers;
    auto& ids=command.mVariable.mEntities;
    if (!members.empty()) {
        ids.ResetStorage();
        for (auto* entity:members) {
            if (entity && entity->mVariable.mUnknown118) {
                auto id=entity->mConstant.mEntity;
                ids.InsertRange(ids.end(),&id,&id+1);
            }
        }
    }
    if (members.empty() || ids.empty()) {
        if (command.mUnknown148) {
            Append(frame.mHiddenCommandIds,command.mConstant.mId);
            command.mUnknown148=false;
        }
        if (members.empty()) delete &command;
        return;
    }
    if (!command.mUnknown148) {
        Append(frame.mNewCommands,command.mConstant);                           // 0x7f5520
        command.mUnknown148=true;
    }
    Append(frame.mCommands,STICommandUpdate{command.mConstant.mId,command.mVariable}); // 0x7f55c0
}
} // namespace

CCommandDB::~CCommandDB() {
    // The original expects an empty database here. Release any residual
    // commands without re-entering Remove on a partially destroyed database.
    if (mSim && mSim->mCommandManager==this) mSim->mCommandManager=nullptr;
    for (auto [id,command]:mCommands) {
        if (!command) continue;
        command->mSim=nullptr;
        command->mUnit.Set(nullptr);
        delete command;
    }
}

CUnitCommand* CCommandDB::Create(SUnitCommand value) {
    if (!mSim || mSim->mCommandManager!=this)
        throw std::logic_error("command database is not bound to its simulation");
    if ((unsigned(value.mId)&0xff000000u)==0xff000000u) {
        value.mId=int(mIds.Allocate() | 0x80000000u);
    }
    auto id=unsigned(value.mId);
    if (mCommands.count(id)) throw std::logic_error("duplicate command ID");
    auto command=std::make_unique<CUnitCommand>(mSim,value);
    mCommands.emplace(id,command.get());
    return command.release();
}

CUnitCommand* CCommandDB::Find(int id) const {
    auto it=mCommands.find(unsigned(id));
    return it==mCommands.end()?nullptr:it->second;
}

void CCommandDB::Remove(int id) {
    mCommands.erase(unsigned(id));
    if ((unsigned(id)&0xff000000u)==0x80000000u) mIds.Release(unsigned(id)&0xffffffu);
    Append(mRemoved,id);                                                       // 0x7ec430
}

void CCommandDB::Update(bool force,STISnapshotVectors& frame) {
    for (auto it=mCommands.begin();it!=mCommands.end();) {
        auto* command=(it++)->second;
        Publish(*command,force,frame);
    }
    mRemoved.swap(frame.mRemovedCommandIds);                                   // 0x7ed9b0
    mIds.Update();
}
} // namespace Moho
