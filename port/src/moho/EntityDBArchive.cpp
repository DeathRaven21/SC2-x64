#include "EntityDBArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "EntityDB.h"
#include "CollisionBeam.h"
#include "EntityDBCollections.h"
#include "EntitySet.h"
#include "ProjectileArchive.h"
#include "Prop.h"
#include "PropArchive.h"
#include "ShieldArchive.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "ReconArchive.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
using namespace gpg;
using namespace archive_fields;

// The serialized entity index is the owning root. On x64 a live owner
// belongs to the simulation spawn service and a pending deletion belongs
// to the database. The sorted index continues to expose both as pointers.
struct EntityDBArchive {
    static constexpr unsigned endId=0xf0000000u;
    std::map<unsigned,Entity*> index;
    std::map<unsigned,std::unique_ptr<Entity>> active;
    std::list<std::unique_ptr<Entity>> pending;
    std::map<unsigned,IdPool> ids;
    std::vector<EntitySetBase*> sets;
    Sim* sim=nullptr;

    static void Save(WriteArchive* a,void* object,int,RRef*) {                // 0x772150
        auto& db=*static_cast<EntityDB*>(object);
        for (auto& record:db.mEntities) {                                     // 0x76d2a0
            EntId key{record.first};
            if (key.value==endId) throw std::logic_error("reserved EntityDB archive terminator");
            Field(*a,key);
            RRef owner{};
            a->WritePointer(REF_MakeDynamic(record.second),kTrackOwned,&owner);
        }
        EntId terminator{endId};
        Field(*a,terminator);
        Field(*a,db.mIds);

        auto& head=db.mEntitySets;                                            // 0x76d600
        for (auto* link=head.mNext;link!=&head;link=link->mNext)
            TransferUnowned(*a,static_cast<EntitySetBase*>(link));
        TransferUnowned<EntitySetBase>(*a,nullptr);

        std::list<Entity*> queue;
        for (const auto& entry:db.mDeferred) queue.push_back(entry.get());
        Field(*a,queue);
    }

    void ReadIndex(ReadArchive& archive,EntityDB& db) {                        // 0x76d400
        for (;;) {
            EntId id{endId};
            Field(archive,id);
            if (id.value==endId) return;
            RRef owner{};                                                      // 0x771590
            auto* info=archive.ReadPointer(&owner);
            Entity* e=nullptr;
            if (info->mObj) {
                if (info->mState!=kTrackUnowned)
                    throw std::runtime_error("entity already owned in database archive");
                auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<Entity>());
                e=static_cast<Entity*>(ref.mObj);
                if (!e || e->mRegistered || e->mConstant.mEntity.value!=id.value)
                    throw std::runtime_error("invalid entity in database archive");
                if (!e->mSim || (sim && sim!=e->mSim) || (e->mSim->mEntities && e->mSim->mEntities!=&db))
                    throw std::runtime_error("entity belongs to another simulation");
                sim=e->mSim;
            }
            if (!index.emplace(id.value,e).second)
                throw std::runtime_error("duplicate ID in database archive");
            // A null value represents an ID reserved before Bind.
            if (e) {
                active.emplace(id.value,e);
                info->mState=kTrackOwned;
            }
        }
    }

    void ReadQueue(ReadArchive& archive) {
        std::list<Entity*> queue;
        Field(archive,queue);
        for (auto* e:queue) {
            if (!e) {
                pending.emplace_back();
                continue;
            }
            auto it=active.find(e->mConstant.mEntity.value);
            if (it==active.end() || it->second.get()!=e)
                throw std::runtime_error("deferred deletion has no entity owner");
            pending.push_back(std::move(it->second));
            active.erase(it);
        }
    }

    void Publish(EntityDB& db) {
        auto* host=sim ? sim->mSpawn : nullptr;
        if (sim && (!host || (host->mOwner && host->mOwner!=sim) || !host->mActive.empty()))
            throw std::logic_error("loading entities requires an empty spawn service");

        // Install only after all owners and aliases have been validated.
        // Neither Activate nor Retire is appropriate here. Both deliver
        // gameplay events that already happened in the saved simulation.
        db.RestoreIndex(index);
        db.mIds.swap(ids);
        db.mDeferred.swap(pending);
        if (host) {
            sim->mEntities=&db;
            host->mOwner=sim;
            host->mActive.swap(active);
        }
        for (auto* set:sets) set->MoveToTailOf(&db.mEntitySets);
        // 0x876e49..0x876e74. The live world normally runs this in its
        // finalization pass. Also rebuild the heap for an isolated restore.
        for (auto& entry:db.Entries()) if (entry.second) {
            if (auto* prop=entry.second->AsProp()) prop->RestoreBoundedHandle();
            if (auto* unit=entry.second->AsUnit();unit && unit->mArmy)
                unit->mArmy->RestoreUnitLinks(*unit);
        }
    }

    static void Load(ReadArchive* a,void* object,int,RRef*) {                  // 0x7720c0
        auto& db=*static_cast<EntityDB*>(object);
        if (!db.mEntities.empty() || !db.mDeferred.empty() || !db.mHeap.empty())
            throw std::logic_error("loading entities requires a fresh database");
        EntityDBArchive state;
        state.ReadIndex(*a,db);
        Field(*a,state.ids);
        for (;;) {                                                            // 0x76d520
            EntitySetBase* set=nullptr;
            TransferUnowned(*a,set);
            if (!set) break;
            state.sets.push_back(set);
        }
        state.ReadQueue(*a);
        state.Publish(db);
    }
};

void ENTITYDB_RegisterArchive() {
    ENTITYDB_RegisterCollections();
    RECON_RegisterArchive();
    PROJECTILE_RegisterArchive();
    BEAM_RegisterArchive();
    PROP_RegisterArchive();
    SHIELD_RegisterArchive();
    static BlueprintType<EntityDB> type("EntityDB",".?AVEntityDB@Moho@@",    // 0x76d090, 0x76d0f0
        [](auto& t){ t.Defaults(); });
    static SerSaveLoadHelper<EntityDB> fields(EntityDBArchive::Load,EntityDBArchive::Save);
}
} // namespace Moho
