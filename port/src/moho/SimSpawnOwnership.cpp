#include "SimSpawn.h"
#include "AiAttacker.h"
#include "AiSkirmishBase.h"
#include "AiTransport.h"
#include "Entity.h"
#include "CollisionBeam.h"
#include "EntityAttach.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "EntitySpatial.h"
#include "NavigationManager.h"
#include "SimBeat.h"
#include "Unit.h"
#include "UnitLifecycle.h"
#include "UnitMotion.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
void RemovePending(Entity& entity) {
    if (!entity.mSim) return;
    auto& q=entity.mSim->mDestroyed;
    q.erase(std::remove(q.begin(),q.end(),&entity),q.end());
}

// Unit's override at 0x79b930 runs before the common Entity retirement.
// Destroy can be requested by script without the combat Kill path ever running.
void RetireUnit(Unit& unit) {
    if (unit.mNavigationAgent) {
        if (auto* manager=dynamic_cast<NavigationManager*>(unit.mSim ? unit.mSim->mGroupPlanner:nullptr))
            manager->RemoveAgent(unit.mNavigationAgent);
        unit.mNavigationAgent=nullptr;
    }
    if (unit.mAttacker) unit.mAttacker->OnDestroy();
    if (unit.mLifecycle && unit.mLifecycle->mFootprintMarked) ReleaseCommandArea(unit);
    if (!unit.IsDead()) {
        CallEntityMethod(static_cast<CScriptObject&>(unit),"SetDead",&unit);
        unit.mVariable.mUnknown115=true;
        if (auto* parent=unit.mUnit77C.Get();parent && !parent->IsDead()) {
            if (parent->mTransport) parent->mTransport->Detach(&unit);
            unit.mUnit77C.Set(nullptr);
        }
        if (unit.mTransport) unit.mTransport->DetachAll(false);
    }
    unit.ReleaseCommandHandlers();
    if (auto* base=unit.mSkirmishBase) base->UnitDestroyed(unit);
}

void NotifyDestroyed(Entity& entity) {
    CallEntityMethod(entity,"OnDestroy");
    if (auto* parent=entity.mParent.Get()) {
        CallEntityMethod(*parent,"OnAttachedDestroyed",&entity);               // 0x75f2e0
        if (entity.mParent.Get()==parent) DetachEntity(entity,*parent);
    }

    // Lua may detach a child or delete a later one during notification.
    // Snapshot the links in their current order and skip expired entries.
    auto children=EntityChildren(entity);
    for (auto& link:children)
        if (auto* child=link.Get()) CallEntityMethod(*child,"OnParentDestroyed",&entity); // 0x75f320

    if (entity.mSpatial && entity.mSim) {
        auto& lights=entity.mSpatial->lights;
        for (const auto& light:lights) entity.mSim->mRemovedLights.push_back(light.id);
        lights.clear();
    }
    if (auto* beam=dynamic_cast<CollisionBeam*>(&entity)) beam->ReleaseEmitter();
}
} // namespace

SimSpawnService::SimSpawnService()=default;

SimSpawnService::~SimSpawnService() {
    // Host shutdown bypasses gameplay script callbacks. Remove any
    // outstanding queue entries before freeing the registered objects.
    if (mOwner && mOwner->mSpawn==this) mOwner->mSpawn=nullptr;
    while (!mActive.empty()) {
        auto node=mActive.extract(mActive.begin());
        RemovePending(*node.mapped());
    }
}

Entity* SimSpawnService::Adopt(std::unique_ptr<Entity> value) {
    if (!value) return nullptr;
    Entity* e=value.get();
    auto* sim=e->mSim;
    auto id=e->mConstant.mEntity;
    if (!e->mRegistered || !sim || !sim->mEntities || sim->mEntities->Find(id)!=e ||
        (mOwner && mOwner!=sim) || (sim->mSpawn && sim->mSpawn!=this)) {
        RemovePending(*e);
        throw std::logic_error("spawned entity must belong to this simulation");
    }
    auto result=mActive.try_emplace(id.value,std::move(value));
    if (!result.second) {
        RemovePending(*e);
        throw std::logic_error("duplicate spawned entity ID");
    }
    mOwner=sim;
    sim->mSpawn=this;
    return e;
}

bool SimSpawnService::Retire(Entity& entity) {
    auto it=mActive.find(entity.mConstant.mEntity.value);
    if (it==mActive.end() || it->second.get()!=&entity) return false;
    auto* db=mOwner->mEntities;
    db->mDeferred.push_back(std::move(it->second));
    mActive.erase(it);
    RemovePending(entity);
    entity.mUnknown1A2=true;
    NotifyDestroyed(entity);                                                  // 0x760110
    return true;
}

void SimBeatServices::DestroyEntity(Entity& entity) {
    if (entity.mUnknown1A2) return;
    if (auto* unit=entity.AsUnit()) RetireUnit(*unit);
    if (entity.mSim && entity.mSim->mSpawn && entity.mSim->mSpawn->Retire(entity)) return;
    // Borrowed entities keep their host-provided lifetime.
    if (!entity.mUnknown1A2) {
        entity.mUnknown1A2=true;
        NotifyDestroyed(entity);
    }
}
} // namespace Moho
