#pragma once
#include "STIStates.h"
#include "gpg/DListNode.h"
#include <map>
#include <list>
#include <memory>
#include <vector>
#include "ScopedWeakPtr.h"
#include "IdPool.h"

namespace Moho {
class Entity;
class Prop;

// The first map in EntityDB indexes the live Entity subobjects by unsigned
// ID. Active simulation entities reserve IDs via Allocate and release them
// during destruction. Index/Unindex handle borrowed entries without an ID pool.
class EntityDB {
public:
    EntityDB();                                                              // 0x76cb10
    EntityDB(const EntityDB&)=delete;
    EntityDB& operator=(const EntityDB&)=delete;
    ~EntityDB();                                                             // 0x76cc90
    EntId Allocate(unsigned prefix);                                          // 0x76cd60
    void Bind(EntId id,Entity&);                                              // 0x76cdf0
    void Release(EntId id);                                                   // 0x76cf70
    // Drop retired references before releasing any of the referenced
    // objects. Shutdown uses this step without advancing the ID pools.
    void ReleaseDeferred();
    void Update();                                                            // 0x76ce40
    void MarkDirty();                                                         // 0x76d030
    bool Index(Entity&);
    void Unindex(Entity&);
    Entity* Find(EntId id) const {                                             // 0x76e110
        auto it=mEntities.find(id.value);
        return it==mEntities.end()?nullptr:it->second;
    }
    struct Range {
        using Iterator=std::map<unsigned,Entity*>::const_iterator;
        Iterator first,last;
        Iterator begin() const { return first; }
        Iterator end() const { return last; }
    };
    Range Entries() const { return {mEntities.begin(),mEntities.end()}; }
    Range ByType(unsigned type) const;
    Range ByArmy(unsigned type,unsigned army) const;
    Range Units() const {                                                     // 0x7b1490, 0x76c600
        return {mEntities.begin(),mEntities.lower_bound(0x10000000u)};
    }
    Range Blips() const {
        return {mEntities.lower_bound(0x30000000u),mEntities.lower_bound(0x40000000u)};
    }
    Range ArmyRange(unsigned army) const {
        if (army>=4096) return {mEntities.end(),mEntities.end()};
        auto first=mEntities.lower_bound(army<<20);                           // 0x76c580
        auto last=army==4095 ? mEntities.end() : mEntities.lower_bound((army+1)<<20); // 0x76c5b0
        return {first,last};
    }
private:
    friend class Prop;
    friend struct EntityDBArchive;
    void RestoreIndex(std::map<unsigned,Entity*>&);
    int QueueBoundedProp(Prop&);                                              // 0x76d670
    void RemoveBoundedProp(int handle);                                      // 0x76d740
    std::map<unsigned,Entity*> mEntities;
public:
    // Entity sets, including CSquad, register their links for cleanup.
    gpg::DListNode mEntitySets;                                              // +0x18
    std::map<unsigned,IdPool> mIds;                                          // +0x0c
    std::list<std::unique_ptr<Entity>> mDeferred;                              // +0x20, drained by Update

    // 0x76cc40. Weak records with a two-word priority and a handle.
    struct Record {
        int first=0,second=0;
        ScopedWeakPtr<Entity> entity;
        int handle=0;
    };
    std::vector<Record> mHeap;                                                // +0x2c
    std::vector<int> mIndices;                                                // +0x3c
    int mFree=-1;                                                             // +0x4c

};
} // namespace Moho
