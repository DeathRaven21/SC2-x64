#include "CUnitCommand.h"
#include "BlueprintType.h"
#include "CommandDB.h"
#include "EntityRuntime.h"
#include "LuaFactory.h"
#include "SimLog.h"
#include "Unit.h"
#include "InstanceCounter.h"
#include "RWeakPtrType.h"
#include "SerializedEnum.h"

namespace Moho {
namespace {
InstanceCounter counter{"class Moho::CUnitCommand"};                           // 0x18f90d4
using Channel=Broadcaster<ECommandEvent>;

LuaObject CommandPrototype(Sim* sim) {                                         // 0x7f76f0
    static LuaMetatableFactory factory{LuaSaveSlot::Command};                  // 0x1577dc4
    return sim->mLua ? factory.Get(sim->mLua) : LuaObject{};
}

void DescribeType(BlueprintType<CUnitCommand>& type) {                            // 0x7f2e00
    CUnitCommand sample;
    type.Base<CScriptObject>();                                                // 0x7f7630
    auto offset=std::uintptr_t(static_cast<Channel*>(&sample))-std::uintptr_t(&sample);
    auto* broadcaster=gpg::RTYPE_Of<Channel>();
    type.AddBase({broadcaster->GetName(),broadcaster,int(offset)});             // 0x7f7690
    type.mVersion=2;
}
} // namespace

CUnitCommand::CUnitCommand() { counter.Update(1); }
CUnitCommand::CUnitCommand(Sim* sim,const SUnitCommand& cmd)
    : CScriptObject(CommandPrototype(sim)),mSim(sim),mConstant(cmd),mVariable(cmd),
      mTarget(cmd.mTarget,*sim),mSequence(sim->mCommandSequence++),mData(cmd.mData) {
    sim->mSync.Update(&mConstant.mId,4);
    sim->mSync.Update(&mVariable.mType,4);
    if (cmd.mUnknown04!=-1 && sim->mCommandManager) {
        if (auto* parent=sim->mCommandManager->Find(cmd.mUnknown04)) {
            auto linked=parent->LinkedCommands();
            for (auto& ref:linked) {
                if (auto* child=ref.Get()) {
                    Link(*child);
                    child->Link(*this);
                }
            }
            Link(*parent);
            parent->Link(*this);
        }
    }
    counter.Update(1);
}

void CUnitCommand::Link(CUnitCommand& other) {
    if (mVariable.mType==other.mVariable.mType)
        AppendLinked(ScopedWeakPtr<CUnitCommand>(&other));
}

CUnitCommand::~CUnitCommand() {
    // A blank command can have a Sim before its ID has been restored. Only
    // a registered command can release that ID and modify the sync digest.
    if (mSim && mSim->mCommandManager && mSim->mCommandManager->Find(mConstant.mId)==this) {
        if (auto* unit=mUnit.Get()) {
            MarkDestroyed(*unit);
            mUnit.Set(nullptr);
        }
        SIM_Log(*mSim,"Deleting command 0x%08x\n",unsigned(mConstant.mId));
        mSim->mSync.Update(&mConstant.mId,4);
        mSim->mCommandManager->Remove(mConstant.mId);
    }
    counter.Update(-1);
}
int CUnitCommand::InstanceCount() { return counter.Update(0); }

gpg::RType* CUnitCommand::GetClass() const { return gpg::RTYPE_Of<CUnitCommand>(); }
gpg::RRef CUnitCommand::GetDerivedObjectRef() { return {this,GetClass()}; }

bool CUnitCommand::LinkedFlagsSet() const {
    if (mLinked.empty()) return true;
    if (!Flag14C()) return false;
    for (const auto& link:mLinked) {
        auto* command=link.Get();
        if (command && !command->Flag14C()) return false;
    }
    return true;
}

void CUnitCommand::RegisterReflection() {
    CScriptObject::RegisterReflection();
    detail::RegisterSerializedEnum<ECommandEvent>("ECommandEvent",".?AW4ECommandEvent@Moho@@");
    RegisterBroadcaster<ECommandEvent>(".?AV?$Broadcaster@W4ECommandEvent@Moho@@@Moho@@",
                                       ".?AV?$Listener@W4ECommandEvent@Moho@@@Moho@@");
    static BlueprintType<CUnitCommand> type("CUnitCommand",".?AVCUnitCommand@Moho@@",DescribeType);
    static RWeakPtrType<CUnitCommand> weak(".?AV?$WeakPtr@VCUnitCommand@Moho@@@Moho@@");
}
} // namespace Moho
