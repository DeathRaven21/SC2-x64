#include "../src/moho/EntityDB.h"
#include "../src/moho/EngineStats.h"
#include "../src/moho/CommandUnits.h"
#include "../src/moho/Entity.h"
#include "entitydb_fixture.h"

namespace entitydb {
using namespace Moho;
struct Deferred : Entity {
    U value;
    explicit Deferred(U n):value(n) {}
    ~Deferred() override { Print(value); }
};
struct Retired final : Entity {
    EntitySetBase& stored;
    Entity* live;
    Retired(EntitySetBase& set,Entity& keep) : stored(set),live(&keep) { mUnknown1A2=true; }
    ~Retired() override {
        Check(stored.mMembers.size()==1 && stored.mMembers[0]==live);
    }
};
struct Native {
    Sim sim;
    EntityDB db;
    Entity objects[count];
    Native() {
        sim.mEntities=&db;for (auto& e:objects) e.mSim=&sim;
        auto& e=objects[0];
        {
            EntityDB other;
            Check(other.mFree==-1 && !e.mWeakHead);
            other.mHeap.resize(3);
            for (auto& item:other.mHeap) item.entity.Set(&e);
            other.mIndices.resize(3);
            Check(e.mWeakHead);
        }
        Check(!e.mWeakHead);
        {
            EntitySetBase stored;
            EntityDB closing;
            stored.MoveToTailOf(&closing.mEntitySets);
            auto cargo=std::make_unique<Retired>(stored,e);
            Entity* members[]={cargo.get(),&e};
            stored.mMembers.InsertRange(stored.mMembers.end(),members,members+2);
            closing.mDeferred.push_back(std::move(cargo));
        }
    }
    void Allocate(U slot,U prefix) {
        auto id=db.Allocate(prefix);
        Print(id.value);Check(!db.Find(id));
        auto& e=objects[slot];
        e.mConstant.mEntity=id;
        db.Bind(id,e);
        Check(db.Find(id)==&e);
    }
    void Release(U slot) {
        auto id=objects[slot].mConstant.mEntity;
        Print(id.value);db.Release(id);Check(!db.Find(id));
    }
    void Stats() {
        for (auto* name:names) {
            auto* item=EngineStats::Get().GetItem(name,false);
            if (item) Check(item->mType==2 && !item->mMode);
            Print(item?U(item->mValue.load()):~0u);
        }
    }
    void Tick(const std::array<bool,count>& live,U mask,U turn) {
        EntitySetBase set;
        for (U i=0;i<count;++i) if (live[i]) {
            Entity* e=&objects[i];
            e->mUnknown1A2=(mask>>(i%32))&1;
            set.mMembers.InsertRange(set.mMembers.end(),&e,&e+1);
        }
        set.Link().MoveToTailOf(&db.mEntitySets);
        for (U i=0;i<3;++i) db.mDeferred.push_back(std::make_unique<Deferred>(turn*3+i));
        db.Update();
        Check(db.mDeferred.empty());
        for (auto* e:set.mMembers) Print(e->mConstant.mEntity.value);
    }
    void Ranges(U army) {
        auto trace=[](const EntityDB::Range& range) {
            for (auto& item:range) Print(item.first);
            std::putchar('/');
        };
        trace(db.Units());
        for (unsigned k:{1,2,4,5}) trace(db.ByType(k));
        for (unsigned k:{1,2,4,5}) trace(db.ByArmy(k,army));
    }
    void Dirty() {
        db.MarkDirty();
        while (!sim.mDirty.Empty()) {
            auto* d=static_cast<Entity::DirtyLink*>(sim.mDirty.mNext);
            Print(d->entity->mConstant.mEntity.value);d->Unlink();
        }
    }
};
} // namespace entitydb
int main(int argc,char** argv) { return entitydb::Cases<entitydb::Native>(argc,argv); }
