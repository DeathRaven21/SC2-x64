#include "entitydbser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDBArchive.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntitySet.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/UnitInitialization.h"
#include "../src/moho/UnitLifecycle.h"

namespace entityser {
using namespace Moho;
using namespace gpg;
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"test-unit",&spec};
    EntitySetBase sets[3];
    RType* type;
    Native() {
        ENTITYDB_RegisterArchive();
        ENTITYDB_RegisterArchive();
        SER_RunHelpers();
        sim.mOccupancy=&map;
        type=bptest::Describe<EntityDB>();
        Check(type->mSerLoad && type->mSerSave);
        auto ref=type->NewRef();
        Check(ref.mType==type && ref.mObj);
        ref.Delete();
        alignas(EntityDB) unsigned char storage[sizeof(EntityDB)]{};
        using Place=RRef*(*)(RRef*,void*);
        using Drop=void(*)(void*);
        reinterpret_cast<Place>(type->mFuncs[3])(&ref,storage);
        Check(ref.mType==type && ref.mObj==storage);
        reinterpret_cast<Drop>(type->mFuncs[5])(storage);
        reinterpret_cast<Place>(type->mFuncs[3])(&ref,nullptr);
        Check(ref.mType==type && !ref.mObj);
    }
    ~Native() {
        Check(!ActiveUnitInstances() && sim.mDirty.Empty());
        sim.mEntities=nullptr;
    }
    void Begin(EntityDB& db,SimSpawnService& spawn) {
        Check(!ActiveUnitInstances() && sim.mDirty.Empty() && !sim.mSpawn);
        sim.mEntities=&db;
        sim.mSpawn=&spawn;
        for (auto& set:sets) Check(set.Empty());
    }
    template<class Archive> void Bind(Archive& a) {
        auto add=[&](RRef r) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) a.PreRegister(r);
            else a.PreRegisterOwned(r);
        };
        add(REF_MakeDynamic(&sim));
        add(REF_MakeDynamic(&bp));
        for (auto& set:sets) add(REF_MakeDynamic(&set));
    }
    template<class Archive> void Extras(Archive& a,EntityDB& db) {
        for (auto& set:sets) {
            EntitySetBase* target=&set;
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) target=nullptr;
            archive_fields::TransferUnowned(a,target);
            Check(target==&set);
        }
        IdPool pool;
        archive_fields::Field(a,pool);
        archive_fields::Field(a,pool);
        std::unique_ptr<Entity> null;
        archive_fields::TransferOwned(a,null);
        Check(!null);
        Check(pool.mNextId==0);
        Check(REF_UpcastStatic(REF_MakeDynamic(sets),RTYPE_Of<EntitySetBase>()).mObj==sets);
        Check(REF_MakeDynamic(&db).mType==type);
    }
    void Add(EntityDB& db,SimSpawnService& spawn,Batch b) {
        Unit* units[4]{};
        Entity* actors[5]{};
        for (U j=0;j<b.Count();++j) {
            auto id=db.Allocate(b.Prefix(j));
            Check(id.value==b.Prefix(j));
            std::unique_ptr<Entity> owner;
            if (j<b.Units()) {
                auto unit=std::make_unique<Unit>(sim,0x100);
                CountUnitInstance(*unit);
                InitializeUnitConstants(unit->mUnitConstant);
                unit->mConstant.mBlueprint=&bp;
                unit->mLastBuildTick=int(b.i*7+j);
                if (j%2) {
                    auto& q=unit->EnsureLifecycle().mCommandQueue;
                    q=std::make_unique<CUnitCommandQueue>(unit.get());
                    unit->mCommandQueue=q.get();
                    q->mUnknown24=b.i*31+j;
                    q->ResetDirty();
                }
                units[j]=unit.get();
                owner=std::move(unit);
            } else owner=std::make_unique<Entity>(sim,0x800);
            owner->mConstant.mEntity=id;
            owner->mUnknown1D8=(b.i+j)%6;
            owner->mRegistered=true;
            db.Bind(id,*owner);
            actors[j]=spawn.Adopt(std::move(owner));
        }
        for (U j=0;j<b.Units();++j) {
            units[j]->mRelatedUnit.Set(units[(j+1)%b.Units()]);
            units[j]->mBuildTarget.Set(actors[b.Count()-1]);
        }
        if (b.Reserved()) Check(db.Allocate(Batch::reservation).value==Batch::reservation);
        for (U j=b.Count();j--;) if (b.Pending(j)) Check(spawn.Retire(*actors[j]));
        for (U j=0;j<b.Sets();++j) sets[b.SetIndex(j)].MoveToTailOf(&db.mEntitySets);
    }
    void CheckRestored(EntityDB& db,SimSpawnService& spawn,Batch b) {
        auto& head=db.mEntitySets;
        auto* node=head.mNext;
        for (U j=0;j<b.Sets();++j) {
            Check(node==&sets[b.SetIndex(j)]);
            node=node->mNext;
        }
        Check(node==&head);
        Check(db.mIds.size()==b.Count()+b.Reserved());
        Check(spawn.ActiveCount()+db.mDeferred.size()==b.Count());
        auto pending=db.mDeferred.begin();
        for (U j=b.Count();j--;) {
            auto* e=db.Find({b.Prefix(j)});
            Check(e && e->mRegistered && e->mSim==&sim && e->mUnknown1A2==b.Pending(j));
            if (j<b.Units()) {
                auto* u=dynamic_cast<Unit*>(e);
                Check(u && u->GetUnitBlueprint()==&bp && u->mLastBuildTick==int(b.i*7+j));
                Check(u->mRelatedUnit.Get()==db.Find({b.Prefix((j+1)%b.Units())}));
                Check(u->mBuildTarget.Get()==db.Find({b.Prefix(b.Count()-1)}));
                auto* q=u->mCommandQueue;
                Check(bool(q)==bool(j%2) && (!q || (q->mUnit==u && q->mUnknown24==b.i*31+j)));
            }
            if (b.Pending(j)) {
                Check(pending!=db.mDeferred.end() && pending->get()==e);
                ++pending;
            }
        }
        Check(pending==db.mDeferred.end());
        if (b.Reserved()) db.Release({Batch::reservation});
        db.Update();
        Check(db.mDeferred.empty());
        for (U j=0;j<b.Count();++j) {
            auto* e=db.Find({b.Prefix(j)});
            Check(bool(e)!=b.Pending(j));
            auto next=db.Allocate(b.Prefix(j));
            std::printf("%x ",next.value);
            db.Release(next);
            if (e && b.i%2) Check(spawn.Retire(*e));
        }
        db.Update();
    }
    static auto File(FILE* f) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f); }
    void Save(FILE* f,U i) {
        EntityDB db;
        SimSpawnService spawn;
        Begin(db,spawn);
        Add(db,spawn,{i});
        BinaryWriteArchive a(File(f));
        Bind(a);
        if (i%2) a.Write(type,&db,nullptr);
        else type->mSerSave(&a,&db,0,nullptr);
        if (i%3==0) Extras(a,db);
        if (Batch{i}.Reserved()) db.Release({Batch::reservation});
        sim.mSpawn=nullptr;
    }
    void Load(FILE* f,U i) {
        EntityDB db;
        SimSpawnService spawn;
        Begin(db,spawn);
        if (i==1) {
            // A disconnected host cannot take ownership. A failed load
            // should also release every new shell and index entry.
            sim.mSpawn=nullptr;
            bool failed=false;
            try {
                BinaryReadArchive bad(File(f));
                Bind(bad);
                bad.Read(type,&db,nullptr);
            } catch (const std::logic_error&) { failed=true; }
            Check(failed && db.Entries().begin()==db.Entries().end() && db.mDeferred.empty());
            Check(!ActiveUnitInstances() && sim.mDirty.Empty());
            std::rewind(f);
            sim.mSpawn=&spawn;
        }
        {
            BinaryReadArchive a(File(f));
            Bind(a);
            if (i%2) a.Read(type,&db,nullptr);
            else type->mSerLoad(&a,&db,0,nullptr);
            if (i%3==0) Extras(a,db);
        }
        CheckRestored(db,spawn,{i});
        sim.mSpawn=nullptr;
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    return entityser::Run<entityser::Native>(argc>1?std::atoi(argv[1]):512);
}
