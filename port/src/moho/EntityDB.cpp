#include "EntityDB.h"
#include "CommandUnits.h"
#include "EngineStats.h"
#include "Entity.h"
#include <stdexcept>

namespace Moho {
namespace {
void Count(EntId id,int delta) {                                              // 0x76c920
    static constexpr const char* names[]{"EntityCount_Unit","EntityCount_Projectile",
        "EntityCount_Prop","EntityCount_Blip","EntityCount_Shield","EntityCount_Other"};
    auto type=id.value>>28;
    auto& stats=EngineStats::Get();
    std::unique_lock<gpg::TimedMutex> guard(stats.mMutex);
    for (auto* path:{"EntityCount",type<6 ? names[type]:"EntityCount_Unknown"}) {
        bool created=false;
        auto* item=stats.FindUnlocked(path,true,&created);
        if (created) { item->SetType(2);item->mMode.store(0); }
        item->Add(delta);
    }
}
} // namespace

EntityDB::EntityDB()=default;
EntityDB::~EntityDB() {
    // A partial simulation shutdown may leave entities in the delete list.
    // Release them while their ID pools are still valid.
    if (!mDeferred.empty()) ReleaseDeferred();
    while (!mEntitySets.Empty()) mEntitySets.mNext->Unlink();
}

EntId EntityDB::Allocate(unsigned prefix) {
    auto& pool=mIds[prefix];
    EntId id{prefix|pool.Allocate()};
    if (!mEntities.emplace(id.value,nullptr).second)
        throw std::logic_error("entity ID already in use");
    Count(id,1);
    return id;
}

void EntityDB::Bind(EntId id,Entity& entity) {
    // The original writes through the returned tree iterator. A missing
    // reservation would instead overwrite the sentinel.
    auto it=mEntities.find(id.value);
    if (it==mEntities.end()) throw std::logic_error("missing entity ID reservation");
    it->second=&entity;
}

void EntityDB::Release(EntId id) {
    if (!mEntities.erase(id.value)) throw std::logic_error("invalid entity ID release");
    Count(id,-1);
    mIds[id.value&0xfff00000u].Release(id.value&0xfffffu);
}

EntityDB::Range EntityDB::ByType(unsigned type) const {
    return {mEntities.lower_bound(type<<28),
            type==15 ? mEntities.end():mEntities.lower_bound((type+1)<<28)};
}

EntityDB::Range EntityDB::ByArmy(unsigned type,unsigned army) const {
    // 0xff is the no-army code. The end of that bucket is the start of
    // the next type, even when incrementing the byte would wrap.
    return ArmyRange((type<<8)|army);
}

void EntityDB::ReleaseDeferred() {
    for (auto* item=mEntitySets.mNext;item!=&mEntitySets;item=item->mNext)
        static_cast<EntitySetBase*>(item)->Prune();
    while (!mDeferred.empty()) {
        auto dying=std::move(mDeferred.front());
        mDeferred.pop_front();
    }
}

void EntityDB::Update() {
    ReleaseDeferred();
    for (auto& item:mIds) item.second.Update();
}

void EntityDB::RestoreIndex(std::map<unsigned,Entity*>& index) {
    // Restored entries bypass Allocate. Account for the later Release
    // without changing the serialized ID pools or firing creation hooks.
    for (auto& item:index) Count(EntId{item.first},1);
    mEntities.swap(index);
    for (auto& item:mEntities) if (item.second) item.second->mRegistered=true;
}

void EntityDB::MarkDirty() {
    for (auto& item:mEntities) {
        auto* e=item.second;
        if (e && e->mSim) e->mDirty.MoveToTailOf(&e->mSim->mDirty);
    }
}
} // namespace Moho
