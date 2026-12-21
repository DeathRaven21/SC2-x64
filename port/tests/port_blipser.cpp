#include "blipser_fixture.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/MeshBlueprint.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/EntityDBArchive.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ReconArchive.h"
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
    RMeshBlueprint mesh{"mesh",&spec};
    std::shared_ptr<CAniPose> pose=std::make_shared<CAniPose>();
    RType* blip;
    Native() {
        ENTITYDB_RegisterArchive();
        RECON_RegisterArchive();
        SER_RunHelpers();
        sim.mOccupancy=&map;
        pose->mScale=4.5f;
        bptest::Describe<SPerArmyReconInfo>();
        bptest::Describe<std::vector<SPerArmyReconInfo>>();
        blip=bptest::Describe<ReconBlip>();
        Check(RTYPE_Of<SPerArmyReconInfo>()->mVersion==1);
        Check(blip->mSerLoad && blip->mSerSave && blip->mSerLoadConstruct && blip->mSerSaveConstructArgs);
    }
    ~Native() { Check(!ReconBlip::InstanceCount() && !ActiveUnitInstances() && sim.mDirty.Empty()); }
    void Begin(EntityDB& db,SimSpawnService& spawn) {
        Check(!ReconBlip::InstanceCount() && !ActiveUnitInstances() && sim.mDirty.Empty());
        sim.mEntities=&db;
        sim.mSpawn=&spawn;
    }
    template<class Archive> void Bind(Archive& a) {
        for (auto r:{REF_MakeDynamic(&sim),REF_MakeDynamic(&bp),REF_MakeDynamic(&mesh)}) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) a.PreRegister(r);
            else a.PreRegisterOwned(r);
        }
    }
    void Fill(SPerArmyReconInfo& info,U key) {
        info.mFlags=Contact::Mask(key);
        info.mVisible=Contact::Visible(key);
        info.mHealth=Scalar(key);
        info.mMaxHealth=Scalar(key+1);
        info.mBuildProgress=Scalar(key+2);
        info.mDead=Contact::Dead(key);
    }
    void Verify(const SPerArmyReconInfo& info,U key,bool retain=false) {
        Check(info.mFlags==Contact::Mask(key) && info.mVisible==Contact::Visible(key));
        if (info.mVisible) {
            Check(info.mHealth==Scalar(key) && info.mMaxHealth==Scalar(key+1));
            Check(info.mBuildProgress==Scalar(key+2) && info.mDead==Contact::Dead(key));
        } else if (retain) Check(info.mHealth==711.f && info.mDead);
    }
    template<class Archive> void Extra(Archive& a,Contact d) {
        constexpr bool read=std::is_same_v<Archive,BinaryReadArchive>;
        SPerArmyReconInfo info;
        if constexpr (read) { info.mHealth=711; info.mDead=true; }
        else Fill(info,d.i);
        RRef owner{};
        auto* intel=RTYPE_Of<SPerArmyReconInfo>();
        if constexpr (read) intel->mSerLoad(&a,&info,1,&owner);
        else intel->mSerSave(&a,&info,1,&owner);
        Verify(info,d.i,read);
        if constexpr (read) info={};
        archive_fields::Field(a,info);
        Verify(info,d.i);
        std::vector<SPerArmyReconInfo> values;
        auto* type=RTYPE_Of<decltype(values)>();
        auto* idx=type->IsIndexed();
        Check(idx!=nullptr);
        idx->SetCount(&values,int(read?(d.i+5)%10:d.i%10));
        if constexpr (!read) for (U j=0;j<values.size();++j) Fill(values[j],d.i+j);
        archive_fields::Field(a,values);
        Check(idx->GetCount(&values)==int(d.i%10));
        bptest::Lexical(type,&values);
        for (U j=0;j<values.size();++j) {
            auto r=idx->SubscriptIndex(&values,int(j));
            Check(r.mObj==&values[j] && r.mType==RTYPE_Of<SPerArmyReconInfo>());
            Verify(values[j],d.i+j);
        }
    }
    static auto File(FILE* f) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f); }
    void Save(FILE* f,U i) {
        Contact d{i};
        EntityDB db;
        SimSpawnService spawn;
        Begin(db,spawn);
        Unit* source=nullptr;
        if (d.Source()) {
            auto u=std::make_unique<Unit>(sim,0x100);
            CountUnitInstance(*u);
            InitializeUnitConstants(u->mUnitConstant);
            u->mConstant.mBlueprint=&bp;
            u->mConstant.mEntity=db.Allocate(d.Prefix());
            u->mUnknown1D8=int(i%6);
            db.Bind(u->mConstant.mEntity,*u);
            u->mRegistered=true;
            source=u.get();
            spawn.Adopt(std::move(u));
        }
        for (U j=0;j<d.Count();++j) {
            auto p=std::make_unique<ReconBlip>(sim);
            auto& b=*p;
            b.mConstant.mEntity=db.Allocate(0x30100000);
            Check(b.mConstant.mEntity.value==d.Id(j));
            b.mConstant.mBlueprint=&bp;
            b.mUnknown1D8=int((i+j)%6);
            b.mSource.Set(source);
            b.mSourceMobile=d.Flag(j,1);
            b.mOffset={Scalar(i+j),Scalar(i+j+1),Scalar(i+j+2)};
            b.mUnitConstant.mUnknown0C=d.Flag(j,2);
            b.mUnitVariable.mFlags68[2]=d.Flag(j,3);
            b.mUnitVariable.mFlags68[10]=d.Flag(j,4);
            auto& attr=b.mUnitVariable.mAttributes;
            attr.mUnknownB4=d.Flag(j,5);
            attr.mUnknownB5=d.Flag(j,6);
            attr.mUnknownB6=d.Flag(j,7);
            b.mPerArmy.resize(d.Armies(j));
            for (U k=0;k<b.mPerArmy.size();++k) Fill(b.mPerArmy[k],d.Key(j,k));
            for (auto& army:b.mPerArmy) {
                if (army.mFlags&2) army.mMesh=&mesh;
                if (army.mFlags&4) army.mPoses[0]=army.mPoses[1]=pose;
            }
            db.Bind(b.mConstant.mEntity,b);
            b.mRegistered=true;
            if (source) {
                auto& links=source->EnsureLifecycle().mReconBlips;
                auto* next=&b;
                links.InsertRange(links.end(),&next,&next+1);
            }
            spawn.Adopt(std::move(p));
        }
        Check(ReconBlip::InstanceCount()==int(d.Count()));
        BinaryWriteArchive a(File(f));
        Bind(a);
        RRef owner{};
        auto* p=db.Find({d.Id(0)})->AsBlip();
        if (d.Database()) archive_fields::Field(a,db);
        else if (i%4==2) a.WritePointer(REF_MakeDynamic(p),kTrackOwned,&owner);
        else {
            SerSaveConstructResult result{};
            blip->mSerSaveConstructArgs(&a,p,1,&owner,&result);
            Check(result.mState==kTrackUnowned);
            a.PreRegisterOwned(REF_MakeDynamic(p));
            blip->mSerSave(&a,p,1,&owner);
        }
        Extra(a,d);
    }
    void Load(FILE* f,U i) {
        Contact d{i};
        EntityDB db;
        SimSpawnService spawn;
        Begin(db,spawn);
        std::unique_ptr<ReconBlip> single;
        {
            BinaryReadArchive a(File(f));
            Bind(a);
            RRef owner{};
            if (d.Database()) archive_fields::Field(a,db);
            else if (i%4==2) archive_fields::TransferOwned(a,single);
            else {
                SerConstructResult result;
                blip->mSerLoadConstruct(&a,1,&owner,&result);
                Check(result.mObj && result.mState==kTrackUnowned && result.mType==blip);
                single.reset(static_cast<ReconBlip*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(single.get()));
                blip->mSerLoad(&a,single.get(),1,&owner);
            }
            Extra(a,d);
        }
        Check(ReconBlip::InstanceCount()==int(d.Count()));
        Unit* source=d.Source()?db.Find({d.Prefix()})->AsUnit():nullptr;
        std::shared_ptr<CAniPose> first;
        if (d.Source()) Check(source && source->mLifecycle->mReconBlips.size()==d.Count());
        for (U j=0;j<d.Count();++j) {
            auto& b=single?*single:*db.Find({d.Id(j)})->AsBlip();
            Check(b.mConstant.mEntity.value==d.Id(j) && b.mConstant.mBlueprint==&bp);
            Check(b.mSource.Get()==source && b.mSourceMobile==d.Flag(j,1) && b.IsFake()==d.Flag(j,2));
            if (source) Check(source->mLifecycle->mReconBlips[j]==&b);
            Check(b.mOffset.x==Scalar(i+j) && b.mOffset.y==Scalar(i+j+1) && b.mOffset.z==Scalar(i+j+2));
            Check(b.mAttachedMobile==d.Flag(j,3) && b.mUnitVariable.mFlags68[10]==d.Flag(j,4));
            for (U k=0;k<3;++k) Check(b.mFlags754[k]==d.Flag(j,k+5));
            Check(b.mPerArmy.size()==d.Armies(j));
            for (U k=0;k<b.mPerArmy.size();++k) Verify(b.mPerArmy[k],d.Key(j,k));
            for (auto& army:b.mPerArmy) if (army.mVisible) {
                Check(army.mMesh==((army.mFlags&2)?&mesh:nullptr));
                Check(bool(army.mPoses[0])==bool(army.mFlags&4));
                if (!army.mPoses[0]) continue;
                if (!first) first=army.mPoses[0];
                Check(army.mPoses[0]==first && army.mPoses[1]==first && first->mScale==4.5f);
                Check(!army.mPoses[0].owner_before(first) && !first.owner_before(army.mPoses[0]));
            }
        }
        if (!single) {
            for (U j=0;j<d.Count();++j) Check(spawn.Retire(*db.Find({d.Id(j)})));
            db.Update();
            if (source) Check(source->mLifecycle->mReconBlips.empty());
        } else single.reset();
        Check(!ReconBlip::InstanceCount());
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    return entityser::Run<entityser::Native>(argc>1?std::atoi(argv[1]):512);
}
