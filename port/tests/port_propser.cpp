#include "propser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityDBArchive.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/Prop.h"
#include "../src/moho/PropArchive.h"
#include "../src/moho/PropCreate.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitContacts.h"

namespace entityser {
using namespace Moho;
using namespace gpg;
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D ground{32,32},water{32,32};
    BuildOccupancy map{terrain,ground,water,&grid};
    UnitContactIndex contacts;
    Sim sim;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RPropBlueprint bp{"prop-test",&spec};
    RType* type;
    Native() {
        ENTITYDB_RegisterArchive();
        PROP_RegisterArchive();
        SER_RunHelpers();
        bptest::Describe<SPropPriorityInfo>();
        type=bptest::Describe<Prop>();
        Check(type->mVersion==1);
        map.contacts=&contacts;
        sim.mOccupancy=&map;
    }
    ~Native() { Check(!ActivePropInstances() && sim.mDirty.Empty()); }
    void Begin(EntityDB& db,SimSpawnService& spawn,Scene d) {
        Check(!ActivePropInstances() && sim.mDirty.Empty());
        sim.mEntities=&db;
        sim.mSpawn=&spawn;
        auto& fp=bp.mFootprint;
        fp.mSizeX=std::uint8_t(d.Width());
        fp.mSizeZ=std::uint8_t(d.Height());
        fp.mOccupancyCaps=std::uint8_t(d.Caps());
        bp.mPhysics={d.Block(),d.Destructible()};
    }
    template<class Archive> void Bind(Archive& a) {
        for (auto r:{REF_MakeDynamic(&sim),REF_MakeDynamic(&bp)}) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) a.PreRegister(r);
            else a.PreRegisterOwned(r);
        }
    }
    template<class Archive> void Priority(Archive& a,Scene d) {
        SPropPriorityInfo info{d.Priority(1),d.Tick(2)};
        if constexpr (std::is_same_v<Archive,BinaryReadArchive>) info={};
        archive_fields::Value(a,info.priority);
        archive_fields::Value(a,info.tick);
        Check(info.priority==d.Priority(1) && info.tick==d.Tick(2));
        for (U j=0;j<2;++j) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) info={};
            archive_fields::Field(a,info);
            Check(info.priority==d.Priority(1) && info.tick==d.Tick(2));
        }
    }
    static auto File(FILE* f) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f); }
    void Save(FILE* f,U i) {
        Scene d{i};
        EntityDB db;
        SimSpawnService spawn;
        Begin(db,spawn,d);
        Prop* props[4]{};
        for (U j=0;j<d.Count();++j) {
            auto owner=std::make_unique<Prop>(sim);
            auto& p=*owner;
            auto id=db.Allocate(0x2ff00000);
            Check(id.value==d.Id(j));
            p.mConstant.mEntity=id;
            p.mConstant.mBlueprint=&bp;
            p.mVariable.mTransform28.position={d.X(j),0,d.Z()};
            p.mReclaimMass=Scalar(i+j);
            p.mReclaimEnergy=Scalar(i+j+1);
            p.mReclaimTime=Scalar(i+j+2);
            p.mKilled=d.Killed(j);
            p.mFootprintMarked=d.Marked(j);
            p.mUnknown1D8=int(i%6);
            db.Bind(id,p);
            p.mRegistered=true;
            props[j]=spawn.Adopt(std::move(owner))->AsProp();
        }
        for (U j=d.Count();j--;) if (d.Bounded(j)) {
            sim.mTick=d.Tick(j);
            props[j]->AddBoundedProp(float(d.Priority(j)));
        }
        Check(ActivePropInstances()==int(d.Count()));
        BinaryWriteArchive a(File(f));
        Bind(a);
        RRef owner{};
        if (d.Database()) archive_fields::Field(a,db);
        else if (i%4==2) a.WritePointer(REF_MakeDynamic(props[0]),kTrackOwned,&owner);
        else {
            SerSaveConstructResult result{};
            auto p=props[0];
            type->mSerSaveConstructArgs(&a,p,1,&owner,&result);
            Check(result.mState==kTrackUnowned);
            a.PreRegisterOwned(REF_MakeDynamic(p));
            type->mSerSave(&a,p,1,&owner);
        }
        Priority(a,d);
    }
    void Report(Prop& p,U j,Scene d) {
        Check(p.mConstant.mEntity.value==d.Id(j) && p.GetPropBlueprint()==&bp);
        Check(p.mReclaimMass==Scalar(d.i+j) && p.mReclaimEnergy==Scalar(d.i+j+1));
        Check(p.mReclaimTime==Scalar(d.i+j+2) && p.mKilled==d.Killed(j));
        Check(p.mFootprintMarked==(d.Marked(j)||d.Block()));
        Check(p.HasContact()==d.Destructible() && (p.mBoundedHandle!=-1)==d.Bounded(j));
        std::printf("%d %d %d %d %d %d ",p.mFootprintMarked,p.mObstacleInstalled,p.HasContact(),
                    p.mBoundedHandle,p.mPriority,p.mPriorityTick);
    }
    void Load(FILE* f,U i) {
        Scene d{i};
        EntityDB db;
        SimSpawnService spawn;
        Begin(db,spawn,d);
        std::unique_ptr<Prop> single;
        {
            BinaryReadArchive a(File(f));
            Bind(a);
            RRef owner{};
            if (d.Database()) archive_fields::Field(a,db);
            else if (i%4==2) archive_fields::TransferOwned(a,single);
            else {
                SerConstructResult result;
                type->mSerLoadConstruct(&a,1,&owner,&result);
                Check(result.mObj && result.mState==kTrackUnowned && result.mType==type);
                single.reset(static_cast<Prop*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(single.get()));
                type->mSerLoad(&a,single.get(),1,&owner);
            }
            Priority(a,d);
        }
        for (U j=0;j<d.Count();++j) {
            auto* p=single?single.get():db.Find({d.Id(j)})->AsProp();
            if (!single) p->RestoreBoundedHandle(); // repeating finalization leaves one entry
            Report(*p,j,d);
        }
        Mask(ground.mBits);
        Mask(water.mBits);
        for (const auto& row:db.mHeap)
            std::printf("%d %d %d %x ",row.first,row.second,row.handle,row.entity.Get()->mConstant.mEntity.value);
        if (single) {
            // The original expects finalization before deletion. A standalone
            // load may also be discarded while holding a stale saved handle.
            if (single->mBoundedHandle==0) {
                Prop other(sim);
                other.mConstant.mBlueprint=&bp;
                other.AddBoundedProp(3.f);
                single.reset();
                Check(db.mHeap.size()==1 && db.mHeap.front().entity.Get()==&other);
            } else single.reset();
        } else {
            for (U j=0;j<d.Count();++j) Check(spawn.Retire(*db.Find({d.Id(j)})));
            db.Update();
        }
        Check(!ActivePropInstances() && db.mHeap.empty());
        Mask(ground.mBits);
        Mask(water.mBits);
        sim.mSpawn=nullptr;
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    return entityser::Run<entityser::Native>(argc>1?std::atoi(argv[1]):512);
}
