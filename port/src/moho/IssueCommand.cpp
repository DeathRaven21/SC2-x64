#include "IssueCommand.h"
#include "AiTransport.h"
#include "CommandDB.h"
#include "CommandQueue.h"
#include "DrawMath.h"
#include "EntityDB.h"
#include "Unit.h"
#include <limits>

namespace Moho {
void FilterCommandUnits(Sim& sim,const SUnitCommand& order,CommandUnits& selection) {
    if (order.mType==UNITCOMMAND_Stop) {
        for (auto* entity:selection.mMembers) {
            auto* unit=entity ? entity->AsUnit() : nullptr;
            if (unit && unit->HasCategory("PARALLELBUILDER") &&
                !unit->HasState(2) && !unit->HasState(3) && unit->mAlternateQueue)
                unit->mAlternateQueue->Clear();
        }
        return;
    }
    if (order.mType!=UNITCOMMAND_TransportReverseLoadUnits) return;

    auto candidates=selection;
    selection.mMembers.ResetStorage();
    auto* entity=sim.mEntities ? sim.mEntities->Find(order.mTarget.mEntity) : nullptr;
    auto* passenger=entity ? entity->AsUnit() : nullptr;
    if (!passenger || passenger->IsDead() || !passenger->HasUnitMotion()) return;

    float best=std::numeric_limits<float>::infinity();                       // 0x107d410
    Unit* carrier=nullptr;
    for (auto* candidate:candidates.mMembers) {
        auto* unit=candidate ? candidate->AsUnit() : nullptr;
        if (!unit || unit->IsDead() || unit->IsBeingBuilt()) continue;
        if (!unit->HasCategory("TRANSPORTATION") && !unit->HasCategory("AIRSTAGINGPLATFORM") &&
            !unit->HasCategory("TELEPORTATION")) continue;
        if (!unit->mTransport || !unit->mTransport->CanLoad(passenger->GetUnitBlueprint())) continue;
        auto& goal=passenger->GetPosition();
        auto& pos=unit->GetPosition();
        float x=pos.x-goal.x,z=pos.z-goal.z;
        float score=float(draw::Sqrt(x*x+z*z));
        if (unit->IsIdle()) score*=.5f;
        if (best>score) {
            best=score;
            carrier=unit;
        }
    }
    if (carrier) {
        selection.Insert(carrier);
        selection.Insert(passenger);
    }
}

namespace {
CUnitCommand* Issue(Sim& sim,const SUnitCommand& order,const CommandUnits& units,
                    bool clear,CommandAdmission admit,bool alternate) {
    CommandUnits selection=units;
    FilterCommandUnits(sim,order,selection);
    CUnitCommand* command=nullptr;
    for (auto* entity:selection.mMembers) {
        auto* unit=entity ? entity->AsUnit() : nullptr;
        if (!unit || !admit(order,*unit,clear,selection)) continue;
        auto* queue=alternate ? unit->mAlternateQueue : unit->mCommandQueue;
        if (!queue || (queue->mCommands.size()>500 && !clear)) continue;
        if (!command) command=sim.mCommandManager->Create(order);
        if (clear) {
            queue->mType=order.mType;
            queue->Clear();
        }
        if ((unsigned(order.mUnknown08)>>24)!=0xff) {
            auto index=queue->FindId(order.mUnknown08);
            if (index>=0) queue->Insert(*command,index);
        } else {
            queue->Append(*command);
        }
    }
    if (!command && (unsigned(order.mId)>>24)!=0xff)
        sim.mCommandManager->Remove(order.mId);
    return command;
}
} // namespace

CUnitCommand* UNIT_IssueCommand(Sim& sim,const SUnitCommand& order,const CommandUnits& units,
                                bool clear,CommandAdmission admit) {
    return Issue(sim,order,units,clear,admit,false);
}

CUnitCommand* UNIT_IssueAlternateCommand(Sim& sim,const SUnitCommand& order,const CommandUnits& units,
                                         bool clear,CommandAdmission admit) {
    return Issue(sim,order,units,clear,admit,true);
}
} // namespace Moho
