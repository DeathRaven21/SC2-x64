#include "AiTransportImpl.h"
#include "AiBuilder.h"
#include "AiNavigator.h"
#include "BuildOccupancy.h"
#include "CommandTaskActions.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "IssueCommand.h"
#include "RandomStream.h"
#include "Sim.h"
#include "Unit.h"
#include "UnitAttachment.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
bool ValidDrop(Unit& carrier,Unit& cargo) {
    if (carrier.mVariable.mLayer!=LAYER_Air) return true;
    auto* space=carrier.mSim->mOccupancy;
    auto* footprint=cargo.GetFootprint();
    auto& p=cargo.GetPosition();
    return space && footprint && space->CenterLayers({p.x,p.z},*footprint);
}

// 0x6abf70, 0x6adba0. This is a script damage event, which may be
// intercepted or ignored by the commander script.
void DamageCommander(Unit& unit,Unit& carrier) {
    ScopedWeakPtr<Entity> alive(&unit);
    auto callback=unit.Get("OnDamage");
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && unit.Table().Push()) {
        if (!carrier.Table().PushArgument(L).State()) lua_pushnil(L);
        lua_pushnumber(L,10000);
        lua_pushboolean(L,0);
        lua_pushstring(L,"Damage");
        lua_pcall(L,5,0,0);
    }
    lua_settop(L,top);
}
} // namespace

bool CAiTransportImpl::HasPending(Unit* unit) const {
    const auto& members=mPending.mMembers;
    return std::find(members.begin(),members.end(),static_cast<Entity*>(unit))!=members.end();
}

void CAiTransportImpl::RemovePending(Unit* unit,bool remove) {
    auto& members=mPending.mMembers;
    auto* pos=std::find(members.begin(),members.end(),static_cast<Entity*>(unit));
    if (pos!=members.end()) members.EraseRange(pos,pos+1);
    if (members.begin()==members.end()) mPendingActive=false;
    if (remove) {
        mAttached.erase(std::remove_if(mAttached.begin(),mAttached.end(),[unit](auto& a) {
            return !a.unit.Get() || a.unit.Get()==unit;
        }),mAttached.end());
    }
}

bool CAiTransportImpl::TryDetach(Unit& unit) {
    if (!ValidDrop(*mUnit,unit)) return false;
    int bone=unit.mParentBone;
    // The original continues with queue cleanup even for a stale parent.
    DetachUnit(unit,*mUnit);
    RemovePending(&unit,true);
    unit.mUnit77C.Set(nullptr);
    if (unit.mNavigator) unit.mNavigator->AbortMove(true);
    if (mUnit->mBuilder) mUnit->mBuilder->EnableRepairTasks(true);
    if (auto* pose=mUnit->CurrentPose())
        if (auto* source=pose->SourceBone(bone))
            CallEntityMethod(*mUnit,"OnTransportDetach",source->name.c_str(),unit.Table());
    Notify(AITRANSPORTEVENT_Unload);
    return true;
}

UnitSet CAiTransportImpl::DetachAll(bool dying) {
    // Snapshot both groups before calling scripts or removing attachments.
    UnitSet loose,stored;
    for (auto& link:mUnit->mAttachedEntities) {
        auto* e=link.Get();
        auto* unit=e?e->AsUnit():nullptr;
        if (!unit || unit->IsDead() || (!dying && !ValidDrop(*mUnit,*unit))) continue;
        (Contains(unit)?stored:loose).Insert(unit);
    }
    auto* sim=mUnit->mSim;
    for (auto* entity:loose.mMembers) {
        auto& unit=*entity->AsUnit();
        if (dying && sim->mRandom->mTwister.Unit()<double(.99f)) {
            if (CheckCanBeKilled(unit)) {
                RequireCommandActions(sim).Kill(unit,mUnit,"Damage",0);
                continue;
            }
            if (unit.HasCategory("COMMAND") && CheckCanTakeDamage(unit)) {
                DamageCommander(unit,*mUnit);
                continue;
            }
        }
        Detach(&unit);
    }
    for (auto* entity:stored.mMembers) {
        auto& unit=*entity->AsUnit();
        if (unit.IsDead() || unit.IsDestroyed()) continue;
        if (unit.HasCategory("COMMAND")) RequireCommandActions(sim).Kill(unit,nullptr,"",0);
        else {
            CallEntityMethod(unit,"DestroyedOnTransport");
            MarkDestroyed(unit);
        }
    }
    return loose;
}
} // namespace Moho
