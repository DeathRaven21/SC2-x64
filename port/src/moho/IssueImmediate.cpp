#include "IssueImmediate.h"
#include "CommandCosts.h"
#include "CommandDB.h"
#include "CommandDispatch.h"
#include "CommandList.h"
#include "SimLog.h"
#include "Unit.h"

namespace Moho {
CUnitCommand* UNIT_IssueImmediateCommand(Sim& sim,const SUnitCommand& order,const CommandUnits& units) {
    // Keep the same order even if a notification changes the source set.
    auto members=units.mMembers;                                              // 0x630740, 0x632930
    CUnitCommand* command=nullptr;
    for (auto* entity:members) {
        auto* unit=entity ? entity->AsUnit() : nullptr;
        auto* queue=unit ? unit->mCommandIL : nullptr;
        if (!queue || queue->mCommands.size()>500) continue;
        if (!command) command=sim.mCommandManager->Create(order);
        if (!CanAffordCommand(unit,command,command->mVariable.mUnknown60)) continue;
        PayForCommand(*unit,*command,command->mVariable.mUnknown60);
        AttachCommand(*command,unit);
        queue->Append(command);
        if (unit->mDispatchIL) unit->mDispatchIL->Wake();
        SIM_Log(sim,"UNIT_IssueImmediateCommand, mUnit=0x%08x, cmd=0x%08x\n",
                unit->GetId().value,unsigned(command->mConstant.mId));
        sim.mSync.Update(&unit->mConstant.mEntity.value,4);
        sim.mSync.Update(&command->mConstant.mId,4);
    }
    if (!command && (unsigned(order.mId)&0xff000000u)!=0xff000000u)
        sim.mCommandManager->Remove(order.mId);
    return command;
}
} // namespace Moho
