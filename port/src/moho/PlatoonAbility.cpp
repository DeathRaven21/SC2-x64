#include "PlatoonAbility.h"
#include "CommandControl.h"
#include "IssueImmediate.h"
#include "Platoon.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitCommand.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
CUnitCommand* Submit(Sim& sim,const UnitSet& selected,const std::string& id,
                     const SCommandTarget* target,const gpg::Vector3* position) {
    SUnitCommand order(UNITCOMMAND_Ability);
    if (target) order.mTarget=target->Snapshot();
    else if (position) order.mTarget={STITARGET_Position,{0xf0000000u},*position};
    auto* state=sim.mLua;
    if (!state) throw std::logic_error("missing platoon ability script state");
    lua_newtable(state);
    lua_pushstring(state,id.c_str());
    lua_setfield(state,-2,"AbilityId");
    order.mData=LuaObject(state,-1);
    lua_pop(state,1);

    return UNIT_IssueImmediateCommand(sim,order,selected);
}
CUnitCommandList Issue(CPlatoon& platoon,const std::string& id,const SCommandTarget* target,
                       const gpg::Vector3* position,const bool* active=nullptr) {
    CUnitCommandList commands;
    UnitSet selected;
    auto members=platoon.Units();
    for (auto* entity:members.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (!unit || unit->IsDead()) continue;
        auto* ability=FindUnitAbility(*unit,id);
        if (!ability || !ability->mEnabled) continue;
        if (!platoon.mSim) throw std::logic_error("missing platoon ability clock");
        if (!ability->CanActivate(platoon.mSim->mTick)) continue;
        if (!active || ability->mActivated!=*active) selected.Insert(unit);
    }
    if (selected.mMembers.empty()) return commands;

    if (auto* command=Submit(*platoon.mSim,selected,id,target,position))
        commands.emplace_back(command);
    return commands;
}
} // namespace

void IssueUnitAbility(Sim& sim,Unit& unit,const std::string& id) {
    UnitSet selected;
    selected.Insert(&unit);
    IssueUnitAbility(sim,selected,id);
}
void IssueUnitAbility(Sim& sim,const CommandUnits& selected,const std::string& id) {
    Submit(sim,selected,id,nullptr,nullptr);
}
CUnitCommandList PlatoonToggleAbility(CPlatoon& platoon,const std::string& id,bool active) {
    return Issue(platoon,id,nullptr,nullptr,&active);
}
CUnitCommandList PlatoonAbility(CPlatoon& platoon,const std::string& id) {
    return Issue(platoon,id,nullptr,nullptr);
}
CUnitCommandList PlatoonAbility(CPlatoon& platoon,const std::string& id,const SCommandTarget& target) {
    return Issue(platoon,id,&target,nullptr);
}
CUnitCommandList PlatoonAbility(CPlatoon& platoon,const std::string& id,const gpg::Vector3& position) {
    return Issue(platoon,id,nullptr,&position);
}
} // namespace Moho
