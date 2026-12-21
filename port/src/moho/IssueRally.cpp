#include "IssueCommand.h"
#include "AiBuilder.h"
#include "CommandDB.h"
#include "DrawMath.h"
#include "SimArmy.h"
#include "Unit.h"

namespace Moho {
CUnitCommand* UNIT_IssueRallyCommand(Sim& sim,const SUnitCommand& order,
                                     const CommandUnits& units,bool clear) {
    CUnitCommand* command=nullptr;
    for (auto* entity:units.mMembers) {
        auto* unit=entity ? entity->AsUnit() : nullptr;
        if (!unit || unit->IsDead() || unit->mUnit77C.Get()) continue;
        auto* army=unit->mArmy;
        if (army && army->GetNoRushTicks()>0 && order.mTarget.mType!=STITARGET_None) {
            auto& state=army->mVariable;
            float dx=(state.mPoint164.x+state.mPoint174.x)-order.mTarget.mPosition.x;
            float dz=(state.mPoint164.y+state.mPoint174.y)-order.mTarget.mPosition.z;
            // This entry compares the x87 result before rounding to float.
            if (draw::Sqrt(dz*dz+dx*dx)>state.mUnknown170) continue;
        }
        auto* builder=unit->mBuilder;
        if (!builder || !builder->IsEnabled()) continue;
        if (!command) {
            command=sim.mCommandManager->Create(order);
            command->mUnknown14A=true;
        }
        if (clear) builder->ClearCommands();
        builder->Insert(*command,-1);
    }
    if (!command && (unsigned(order.mId)>>24)!=0xff)
        sim.mCommandManager->Remove(order.mId);
    return command;
}
} // namespace Moho
