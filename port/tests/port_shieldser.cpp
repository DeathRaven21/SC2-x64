#include "shieldser_fixture.h"
#include "../src/moho/ShieldArchive.h"
#include "../src/moho/Shield.h"
#include "../src/moho/ShieldLua.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "gpg/Archive.h"

namespace shieldser {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    Army army;
    Entity actors[6];
    Native() {
        SHIELD_RegisterArchive();
        SHIELD_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        sim.mOccupancy=&map;
        for (U j=0;j<6;++j) actors[j].mConstant.mEntity.value=100+j;
        Check(RTYPE_Of<Shield>()->mVersion==1 && &ShieldMethods()==&ShieldMethods());
    }
    void Populate(Shield& s,const Data& d) {
        s.mConstant.mEntity.value=d.Id();
        s.mUnknown1D8=COLLISIONTEST_Shield;
        for (U j=0;j<d.Members();++j) Check(s.mSeen.Insert(&actors[j]).second);
        if (d.Owner()) s.mOwner.Set(&actors[d.Owner()-1]);
        s.mReflectChance=Scalar(d.i);s.mDamageAbsorb=Scalar(d.i+1);
        s.mReactivateTick=d.Tick();s.mShape=ECollisionShape(d.Shape());
        s.mSize={Scalar(d.i+2),Scalar(d.i+3),Scalar(d.i+4)};
        s.mOwnerTexture=d.Texture();
        s.mActive=d.Active();s.mHasPanels=d.HasPanels();s.mRestoreOldHealth=d.Restore();
        s.mPanels.resize(d.Panels(),PanelDef{});
        for (U j=0;j<d.Panels();++j) {
            auto& q=s.mPanels[j];
            U k=d.i+4*j;
            q.mRotation={Scalar(k),Scalar(k+1),Scalar(k+2),Scalar(k+3)};
            q.mOrnament=d.Ordinal(j);q.mTick=~q.mOrnament;q.mActive=bool(j&1);
        }
    }
    void Verify(Shield& s,const Data& d) {
        Check(s.GetClass()==RTYPE_Of<Shield>() && s.mSim==&sim && s.mConstant.mEntity.value==d.Id());
        Check(s.mOwner.Get()==(d.Owner()?&actors[d.Owner()-1]:nullptr));
        Check(s.mSeen.mMembers.size()==d.Members());
        for (U j=0;j<6;++j) {
            Check(s.mSeen.Contains(&actors[j])==(j<d.Members()));
            auto pos=s.mSeen.LowerBound(&actors[j]);
            if (j<d.Members()) Check(*pos==&actors[j]);
            else Check(pos==s.mSeen.mMembers.end());
        }
        Check(s.mReflectChance==Scalar(d.i) && s.mDamageAbsorb==Scalar(d.i+1));
        Check(s.mReactivateTick==d.Tick() && s.mShape==ECollisionShape(d.Shape()));
        Check(s.mSize.x==Scalar(d.i+2) && s.mSize.y==Scalar(d.i+3) && s.mSize.z==Scalar(d.i+4));
        Check(s.mOwnerTexture==d.Texture() && s.mActive==d.Active() && s.mHasPanels==d.HasPanels());
        Check(s.mRestoreOldHealth==(d.Version()>0 && d.Restore()));
        Check(s.mPanels.size()==d.Panels());
        for (U j=0;j<d.Panels();++j) {
            auto& q=s.mPanels[j];
            U k=d.i+4*j;
            Quaternionf expected{Scalar(k),Scalar(k+1),Scalar(k+2),Scalar(k+3)};
            Check(!std::memcmp(&q.mRotation,&expected,sizeof expected));
            Check(q.mOrnament==d.Ordinal(j) && q.mTick==~q.mOrnament && q.mActive==bool(j&1));
        }
    }
    static void Extras(WriteArchive& a,Shield& s) {
        RRef owner{};
        a.Write(RTYPE_Of<ECollisionShape>(),&s.mShape,&owner);
        a.Write(RTYPE_Of<fastvector<PanelDef>>(),&s.mPanels,&owner);
        if (s.mPanels.size()) a.Write(RTYPE_Of<PanelDef>(),&s.mPanels[0],&owner);
    }
    static void Extras(ReadArchive& a,Shield& s) {
        RRef owner{};
        a.Read(RTYPE_Of<ECollisionShape>(),&s.mShape,&owner);
        a.Read(RTYPE_Of<fastvector<PanelDef>>(),&s.mPanels,&owner);
        if (s.mPanels.size()) a.Read(RTYPE_Of<PanelDef>(),&s.mPanels[0],&owner);
    }
    void Save(FILE* f,U i) {
        Data d{i};
        Shield s(sim,Shield::ArchiveTag{});
        Populate(s,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
        for (auto& actor:actors) a.PreRegisterOwned(REF_MakeDynamic(&actor));
        auto ref=REF_MakeDynamic(&s);
        RRef owner{};
        if (i%3==1) a.WritePointer(ref,kTrackOwned,&owner);
        else {
            SerSaveConstructResult result;
            ref.mType->mSerSaveConstructArgs(&a,&s,d.Version(),&owner,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
            a.PreRegisterOwned(ref);
            ref.mType->mSerSave(&a,&s,d.Version(),&owner);
            Extras(a,s);
        }
    }
    void Load(FILE* f,U i) {
        Data d{i};
        Check(!Shield::InstanceCount());
        {
            std::unique_ptr<Shield> shield;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            a.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            for (auto& actor:actors) a.PreRegister(REF_MakeDynamic(&actor));
            auto* type=RTYPE_Of<Shield>();
            RRef owner{};
            if (i%3==1) {
                auto* info=a.ReadPointer(&owner);
                Check(info->mObj && info->mType==type);
                info->mState=kTrackOwned;
                shield.reset(static_cast<Shield*>(info->mObj));
            } else {
                SerConstructResult result;
                type->mSerLoadConstruct(&a,d.Version(),&owner,&result);
                Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
                shield.reset(static_cast<Shield*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(shield.get()));
                type->mSerLoad(&a,shield.get(),d.Version(),&owner);
                Verify(*shield,d);
                Extras(a,*shield);
            }
            Verify(*shield,d);
        }
        Check(!Shield::InstanceCount() && sim.mShields.empty());
    }
};
} // namespace shieldser
int main(int argc,char** argv) {
    return entityser::Run<shieldser::Native>(argc>1?std::atoi(argv[1]):512);
}
