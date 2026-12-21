#include "CommandDecoder.h"
#include "CommandDB.h"
#include "CommandEdits.h"
#include "AiBuilder.h"
#include "EntityDB.h"
#include "IssueImmediate.h"
#include "Sim.h"
#include "SimBeat.h"
#include "SimArmy.h"
#include "SimConsole.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
bool SimulationCommandSink::CanControl(Sim& sim,Entity& entity) {                                    // 0x87a270
    auto* army=entity.mArmy;
    if (army && army->mVariable.mUnknown160) return false;
    unsigned sender=sim.mConsole.mSender;
    if (army && sender!=0xff && army->mVariable.mSetC0.Contains(sender)) return true;
    return SIM_CheckCheats(sim);
}

namespace {
// 0x87a2c0 checks every participant even when the order belongs to the sender.
CUnitCommand* ControlledCommand(Sim& sim,int id) {
    auto* command=sim.mCommandManager ? sim.mCommandManager->Find(id) : nullptr;
    if (!command) return nullptr;
    for (auto* e:command->mUnits.mMembers) if (!e || !SimulationCommandSink::CanControl(sim,*e)) return nullptr;
    return command;
}

// Command IDs carry the submitting player in their high byte. Only a
// non-null command blocks reuse. The database can also hold reservations.
bool CollectOrderUnits(Sim& sim,const BVIntSet& ids,int commandId,
                       CommandUnits& units,bool requireAll) {
    auto sender=sim.mConsole.mSender;
    if (sender==0xff || sender!=(unsigned(commandId)>>24) ||
        !sim.mCommandManager || sim.mCommandManager->Find(commandId)) return false;
    if (sim.mEntities) {
        for (auto i=ids.GetNext(~0u);i!=ids.Max();i=ids.GetNext(i)) {
            auto* entity=sim.mEntities->Find({i});
            if (!entity) continue;
            if (!SimulationCommandSink::CanControl(sim,*entity)) {
                if (requireAll) return false;
                continue;
            }
            if (auto* unit=entity->AsUnit()) units.Insert(unit);
        }
    }
    return true;
}
} // namespace

void SimulationCommandSink::SetCommandSource(unsigned source) {
    auto& console=mSim.mConsole;
    console.mSender=source<console.mNames.size() ? source : 0xff;
}

void SimulationCommandSink::Advance(unsigned delta) {
    if (mAdvance) mAdvance(mSim,delta);
    else SIM_Advance(mSim,delta);
}

void SimulationCommandSink::EjectOthers() {
    mSim.mOthersEjected=true;
}

void SimulationCommandSink::IssueCommand(const BVIntSet& ids,const SUnitCommand& command,
                                         bool clear,bool immediate) {          // 0x87c520
    CommandUnits units;
    if (!CollectOrderUnits(mSim,ids,command.mId,units,false)) return;
    if (command.mType==UNITCOMMAND_DestroySelf && !SIM_CheckCheats(mSim)) return;
    if (immediate) UNIT_IssueImmediateCommand(mSim,command,units);
    else UNIT_IssueCommand(mSim,command,units,clear,mAdmit ? mAdmit : UNIT_CanIssueCommand);
}

void SimulationCommandSink::IssueMobileFactoryCommand(const BVIntSet& ids,
        const SUnitCommand& command,bool clear) {                              // 0x87c790
    CommandUnits units;
    if (!CollectOrderUnits(mSim,ids,command.mId,units,false)) return;
    UNIT_IssueAlternateCommand(mSim,command,units,clear,mAdmit ? mAdmit : UNIT_CanIssueCommand);
}

void SimulationCommandSink::IssueFactoryCommand(const BVIntSet& ids,
        const SUnitCommand& command,bool clear) {                              // 0x87c9a0
    CommandUnits units;
    if (!CollectOrderUnits(mSim,ids,command.mId,units,true)) return;
    UNIT_IssueRallyCommand(mSim,command,units,clear);
}

void SimulationCommandSink::IncreaseCommandCount(int id,int count) {
    Moho::IncreaseCommandCount(ControlledCommand(mSim,id),count);
}
void SimulationCommandSink::DecreaseCommandCount(int id,int count) {
    Moho::DecreaseCommandCount(ControlledCommand(mSim,id),count);
}
void SimulationCommandSink::SetCommandTarget(int id,const SSTITarget& target) {
    if (auto* command=ControlledCommand(mSim,id))
        Moho::SetCommandTarget(*command,SCommandTarget(target,mSim));
}
void SimulationCommandSink::SetCommandPosition(int id,const gpg::Vector3& point) {
    if (auto* command=ControlledCommand(mSim,id))
        Moho::SetCommandTarget(*command,SCommandTarget(point));
}
void SimulationCommandSink::SetCommandType(int id,EUnitCommandType type) {
    if (auto* command=ControlledCommand(mSim,id)) {
        command->mVariable.mType=type;
        command->mDirty=true;
    }
}
void SimulationCommandSink::SetCommandCells(int id,const gpg::fastvector<SOCellPos>& cells,
                                            const gpg::Vector3& point) {
    if (auto* command=ControlledCommand(mSim,id)) {
        static_cast<gpg::fastvector<SOCellPos>&>(command->mVariable.mCells)=cells;
        command->mDirty=true;
        Moho::SetCommandTarget(*command,SCommandTarget(point));
    }
}
void SimulationCommandSink::RemoveUnitFromCommand(int commandId,EntId id) {
    auto* entity=mSim.mEntities ? mSim.mEntities->Find(id) : nullptr;
    if (!entity || !CanControl(mSim,*entity)) return;
    auto* command=ControlledCommand(mSim,commandId);
    if (!command) return;
    auto* unit=entity->AsUnit();
    if (!unit || unit->IsDead()) return;
    if (auto* queue=unit->mCommandQueue) {
        if (queue->FindId(command->mConstant.mId)!=-1) {
            queue->Remove(*command);
            return;
        }
    }
    auto* builder=unit->mBuilder;
    if (builder && builder->Contains(command)) builder->Remove(*command);
}
} // namespace Moho
