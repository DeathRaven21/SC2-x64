#include "ResearchDB.h"
#include "BlueprintType.h"
#include "InstanceCounter.h"
#include "LuaFactory.h"
#include "RWeakPtrType.h"
#include "STISnapshot.h"
#include "SerializedEnum.h"
#include "Sim.h"
#include "SimLog.h"
#include "SimVectorCount.h"
#include "gpg/RVectorType.h"
#include <algorithm>
#include <memory>
#include <stdexcept>

namespace gpg {
template<> void RVectorType<Moho::ScopedWeakPtr<Moho::CResearchCommand>>::SetCount(
        void* p,unsigned count) const {
    auto& commands=*static_cast<Vector*>(p);
    if (count>commands.size())
        Moho::InsertWeak(commands,commands.size(),count-commands.size(),{});
    else if (count<commands.size()) commands.erase(commands.begin()+count,commands.end());
}
} // namespace gpg

namespace Moho {
namespace {
InstanceCounter counter{"class Moho::CResearchCommand"};                       // 0x18f92b8
using Channel=Broadcaster<EResearchCommandEvent>;

LuaObject Prototype(Sim* sim) {                                               // 0x8b9f20
    static LuaMetatableFactory factory{LuaSaveSlot::Research};                 // 0x1577df4
    return sim && sim->mLua ? factory.Get(sim->mLua) : LuaObject{};
}

void DescribeCommand(BlueprintType<CResearchCommand>& type) {                        // 0x8b74e0
    type.Base<CScriptObject>();                                               // 0x8b9e60
    CResearchCommand sample;
    auto offset=std::uintptr_t(static_cast<Channel*>(&sample))-std::uintptr_t(&sample);
    auto* broadcaster=gpg::RTYPE_Of<Channel>();
    type.AddBase({broadcaster->GetName(),broadcaster,int(offset)});             // 0x8b9ec0
}

template<class T> void Append(std::vector<T>& out,const T& item) {
    // The command constants, variable updates and IDs contain no pointers.
    static_assert(sizeof(SSTIResearchCommandConstantData)==12 && sizeof(STIResearchUpdate)==16 &&
                  sizeof(ResearchCmdId)==4);
    if (out.size()==out.capacity()) out.reserve(SimVectorAppendCapacity<sizeof(T)>(out.size()));
    out.push_back(item);
}

void Publish(CResearchCommand& cmd,bool force,STISnapshotVectors& frame) {     // 0x8b7a00
    if (!force && !cmd.mDirty) return;
    cmd.mDirty=false;
    if (!cmd.mArmy) {
        if (cmd.mPublished) {
            Append(frame.mHiddenResearchIds,cmd.Id());
            cmd.mPublished=false;
        }
        delete &cmd;
        return;
    }
    if (!cmd.mPublished) {
        Append(frame.mNewResearch,cmd.mConstant);
        cmd.mPublished=true;
    }
    Append(frame.mResearch,STIResearchUpdate{cmd.Id(),cmd.mVariable});
}
} // namespace

CResearchCommand::CResearchCommand() { counter.Update(1); }
CResearchCommand::CResearchCommand(Sim* sim,const SResearchCommand& command)
    : CScriptObject(Prototype(sim)),mSim(sim),mConstant(command),mVariable(command) {
    counter.Update(1);
    SIM_Log(*sim,"Creating research command 0x%08x, type=%d\n",Id().value,int(Type()));
    sim->mSync.Update(&mConstant.mId.value,4);
    sim->mSync.Update(&mVariable.mType,4);
}

CResearchCommand::~CResearchCommand() {
    // A blank command can be destroyed before its archive fixups run.
    if (mSim && mSim->mResearchCommands && mSim->mResearchCommands->Find(Id())==this) {
        SIM_Log(*mSim,"Deleting research command 0x%08x\n",Id().value);
        mSim->mSync.Update(&mConstant.mId.value,4);
        mSim->mResearchCommands->Remove(Id());
    }
    counter.Update(-1);
}

int CResearchCommand::InstanceCount() { return counter.Update(0); }
gpg::RType* CResearchCommand::GetClass() const { return gpg::RTYPE_Of<CResearchCommand>(); }
gpg::RRef CResearchCommand::GetDerivedObjectRef() { return {this,GetClass()}; }

void CResearchCommand::RegisterReflection() {
    CScriptObject::RegisterReflection();
    detail::RegisterSerializedEnum<EResearchCommandEvent>("EResearchCommandEvent",".?AW4EResearchCommandEvent@Moho@@");
    RegisterBroadcaster<EResearchCommandEvent>(".?AV?$Broadcaster@W4EResearchCommandEvent@Moho@@@Moho@@",
                                               ".?AV?$Listener@W4EResearchCommandEvent@Moho@@@Moho@@");
    static BlueprintType<CResearchCommand> type("CResearchCommand",".?AVCResearchCommand@Moho@@",DescribeCommand);
    static RWeakPtrType<CResearchCommand> weak(".?AV?$WeakPtr@VCResearchCommand@Moho@@@Moho@@");
}

void RESEARCH_RegisterList() {
    using Link=ScopedWeakPtr<CResearchCommand>;
    using WireLink=WeakPtr<CResearchCommand>;
    static_assert(sizeof(Link)==sizeof(WireLink) && std::is_standard_layout_v<Link>);
    CResearchCommand::RegisterReflection();
    gpg::RTYPE_Register(&typeid(Link),gpg::RTYPE_Of<WireLink>(),
                        ".?AV?$WeakPtr@VCResearchCommand@Moho@@@Moho@@");
    gpg::RTYPE_RegisterVector<Link>(
        ".?AV?$vector@V?$WeakPtr@VCResearchCommand@Moho@@@Moho@@"
        "V?$allocator@V?$WeakPtr@VCResearchCommand@Moho@@@Moho@@@std@@@std@@");
}

void CResearchCommand::Attach(SimArmy* army,ResearchCommandList& list,int index) {
    if (!army) return;
    if (!mArmy) mArmy=army;
    mDirty=true;
    if (index<0) index+=int(list.size())+1;
    InsertWeak(list,std::size_t(index),1,ScopedWeakPtr<CResearchCommand>(this));
}

void CResearchCommand::Detach(ResearchCommandList& list) {
    mArmy=nullptr;
    mDirty=true;
    auto it=std::find_if(list.begin(),list.end(),[this](const auto& link) { return link.Get()==this; });
    if (it!=list.end()) list.erase(it);
}

CResearchCmdDB::~CResearchCmdDB() {
    if (mSim && mSim->mResearchCommands==this) mSim->mResearchCommands=nullptr;
    // Normally empty at shutdown. If a simulation ended before its final
    // update, release the remaining entries without re-entering Remove.
    for (auto& entry:mCommands) if (auto* command=entry.second) {
        command->mSim=nullptr;
        delete command;
    }
}

CResearchCommand* CResearchCmdDB::Create(SResearchCommand value) {
    if (!mSim || mSim->mResearchCommands!=this)
        throw std::logic_error("research command database is not bound to its simulation");
    if (!value.mId.Valid()) value.mId=ResearchCmdId::Make(0x80,mIds.Allocate());
    if (mCommands.count(value.mId.value)) throw std::logic_error("duplicate research command ID");
    auto command=std::make_unique<CResearchCommand>(mSim,value);
    mCommands.emplace(value.mId.value,command.get());
    return command.release();
}

CResearchCommand* CResearchCmdDB::Find(ResearchCmdId id) const {
    auto it=mCommands.find(id.value);
    return it==mCommands.end() ? nullptr:it->second;
}

void CResearchCmdDB::Remove(ResearchCmdId id) {
    mCommands.erase(id.value);
    if (id.value>>24==0x80) mIds.Release(id.Index());
    Append(mRemoved,id);
}

void CResearchCmdDB::Update(bool force,STISnapshotVectors& frame) {
    for (auto it=mCommands.begin();it!=mCommands.end();) {
        auto* command=(it++)->second;
        Publish(*command,force,frame);
    }
    mRemoved.swap(frame.mRemovedResearchIds);                                  // 0x8bdc10
    mIds.Update();
}
} // namespace Moho
