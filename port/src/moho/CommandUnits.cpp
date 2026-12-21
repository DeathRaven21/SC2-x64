#include "CommandUnits.h"
#include "CUnitCommand.h"
#include "NavigationAgent.h"
#include "Unit.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
using List=std::vector<ScopedWeakPtr<CUnitCommand>>;

void MatchGroup(const CommandUnits& participants,NavigationAgent& incoming) {
    for (auto* entity:participants.mMembers) {
        auto* other=static_cast<Unit*>(entity)->mNavigationAgent;
        if (other && other->mTag==incoming.mTag && other->HasGroup() && other!=&incoming) {
            // 0x7f5820, 0x7f5860, 0x7f5830. Retain a weak copy across the
            // membership change, including callbacks that remove the source.
            auto group=other->mGroup;
            if (!group.expired()) incoming.JoinGroup(group);
            return;
        }
    }
}
} // namespace

bool EntitySetBase::Before(const Entity* a,const Entity* b) {
    return a->mConstant.mEntity.value < b->mConstant.mEntity.value;
}

Entity** CommandUnits::LowerBound(Unit* unit) {
    return std::lower_bound(mMembers.begin(),mMembers.end(),unit,Before);
}

std::pair<Entity**,bool> CommandUnits::Insert(Unit* unit) {
    if (!unit) throw std::invalid_argument("null command participant");
    auto** pos=LowerBound(unit);
    Entity* entity=unit;
    if (pos!=mMembers.end() && *pos==entity) return {pos,false};
    auto index=pos-mMembers.begin();
    mMembers.InsertRange(pos,&entity,&entity+1);                              // 0x634a90
    return {mMembers.begin()+index,true};
}

bool CommandUnits::Erase(Unit* unit) {
    if (!unit) return false;
    auto** pos=LowerBound(unit);
    if (pos==mMembers.end() || *pos!=unit) return false;
    mMembers.EraseRange(pos,pos+1);                                           // 0x6a8a20
    return true;
}

void AttachCommand(CUnitCommand& command,Unit* unit,List& queue,int index) {
    if (!unit || unit->IsDead() || unit->IsDestroyed()) return;
    if (index<0) index+=int(queue.size())+1;
    if (std::size_t(index)>queue.size()) throw std::out_of_range("command insertion index");
    if (!command.mUnits.Insert(unit).second) return;
    command.mDirty=true;
    InsertWeak(queue,index,1,ScopedWeakPtr<CUnitCommand>(&command));
    if (command.mUnknown120 && command.mUnits.mMembers.size()>1 && unit->mNavigationAgent)
        MatchGroup(command.mUnits,*unit->mNavigationAgent);
}

void DetachCommand(CUnitCommand& command,Unit* unit,List& queue) {
    if (!command.mUnits.Erase(unit)) return;
    command.mDirty=true;
    auto pos=std::find_if(queue.begin(),queue.end(),                           // 0x7f8080
        [&](const auto& slot) { return slot.Get()==&command; });
    // A stale or mismatched list would cause erase(end()) in the original.
    if (pos!=queue.end()) queue.erase(pos);                                    // 0x65a110
}

void AttachCommand(CUnitCommand& command,Unit* unit) {
    if (!unit || unit->IsDead() || unit->IsDestroyed()) return;
    command.mUnits.Insert(unit);
    command.mDirty=true;
}

void DetachCommand(CUnitCommand& command,Unit* unit) {
    if (command.mUnits.Erase(unit)) command.mDirty=true;
}
} // namespace Moho
