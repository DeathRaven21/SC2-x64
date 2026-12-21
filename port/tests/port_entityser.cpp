#include "entityser_fixture.h"
#include "../src/moho/EntityArchive.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/EntityMotor.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/TextureScroller.h"
#include "gpg/Archive.h"

namespace entityser {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
static void VerifyHelpers() {
    auto* type=RTYPE_Of<Entity>();
    auto args=type->mSerSaveConstructArgs;
    auto ctor=type->mSerLoadConstruct;
    auto del=type->mFuncs[2];
    auto load=type->mSerLoad;
    auto save=type->mSerSave;
    Check(args && ctor && del && load && save);
    SerSaveConstructHelper<Entity> arguments(args);
    SerConstructHelper<Entity> construct(ctor,reinterpret_cast<SerConstructHelper<Entity>::DeleteFn>(del));
    SerSaveLoadHelper<Entity> fields(load,save);
    for (int pass=0;pass<2;++pass) {
        type->mSerSaveConstructArgs=nullptr;
        type->mSerLoadConstruct=nullptr;
        type->mFuncs[2]=nullptr;
        type->mSerLoad=nullptr;
        type->mSerSave=nullptr;
        arguments.Init();
        construct.Init();
        fields.Init();
        Check(type->mSerSaveConstructArgs==args && type->mSerLoadConstruct==ctor);
        Check(type->mFuncs[2]==del && type->mSerLoad==load && type->mSerSave==save);
    }
    SER_RunHelpers();
}
struct Native {
    Army army;
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    Native() {
        ENTITY_RegisterArchive();
        SER_RunHelpers();
        VerifyHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        sim.mOccupancy=&map;
    }
    static void Populate(Entity& actor,U i) {
        actor.mUnknown1D8=int(i%6);
        actor.mUnknown23C=1<<(i%3);
        actor.mUnknown1A0=i&1;actor.mUnknown1A1=i%3==0;actor.mUnknown1A2=i%4==1;
        actor.mTrackWeaponStats=i%5==0;actor.mUnknown2B4=bool(i&32);
        auto& s=*actor.mSpatial;
        s.resource.mName=Name(i+5);
        if (i&1) {
            s.history=std::make_unique<EntityPoseHistory>();
            for (U j=0;j<25;++j) {
                U n=i+7*j;
                s.history->poses[j]={{Scalar(n),Scalar(n+1),Scalar(n+2),Scalar(n+3)},
                                     {Scalar(n+4),Scalar(n+5),Scalar(n+6)}};
            }
            s.history->index=i%25;
        }
        if (i&2) s.collision=std::make_unique<DColPrimSphere>(Sphere{{11,2,13},3},Vector3{Scalar(i+7),0,0});
        if (i&4) {
            s.restoredIntel=std::make_unique<CIntel>();
            s.intel=s.restoredIntel.get();
            s.intel->mFlags[0]={true,bool(i&1)};
        }
        if (i&8) {
            s.scroller=std::make_unique<CTextureScroller>(&actor);
            actor.mPreTick=s.scroller.get();
        }
        if (i&16) {
            s.body=std::make_unique<SPhysBody>(nullptr,PhysBodyParameters{});
            s.body->mMass=Scalar(i+4);
            s.body->mVelocity.x=Scalar(i+6);
        }
        if (i&32) {
            if (i&16) {
                auto m=std::make_unique<MotorFallDown>();
                m->mHeading=Scalar(i+9);m->mAngle=Scalar(i+3);m->mSpeed=Scalar(i+5);
                m->mUprooted=i&1;
                actor.mMotion=std::move(m);
            } else {
                auto m=std::make_unique<MotorSinkAway>();
                m->mSpeed=Scalar(i+9);
                actor.mMotion=std::move(m);
            }
        }
        if (i&64) {
            s.pose=std::make_shared<CAniPose>();
            s.pose->mScale=Scalar(i+3);
        }
        if (i&128) {
            actor.mParent.Set(&actor);
            actor.mParentBone=int(i%11);
            actor.mBone=int(i%7);
            actor.mAttachedEntities.emplace_back(&actor);
            actor.mAttachedEntities.emplace_back();
            actor.mAttachedEntities.emplace_back(&actor);
        }
    }
    void Verify(Entity& actor,U i) {
        auto& s=*actor.mSpatial;
        Check(actor.mUnknown1D8==int(i%6) && actor.mUnknown23C==(1<<(i%3)));
        Check(s.resource.mName==Name(i+5));
        if (i&1) Check(s.history->index==i%25 && s.history->poses[2].rotation.w==Scalar(i+14));
        if (i&2) Check(s.collision->GetSphere()!=nullptr && s.entry->Area().width);
        if (i&4) Check(s.intel==s.restoredIntel.get() && s.intel->mFlags[0].available && s.intel->mFlags[0].enabled==(i&1));
        if (i&8) Check(s.scroller->mEntity==&actor && actor.mPreTick==s.scroller.get());
        if (i&16) Check(s.body->mVelocity.x==Scalar(i+6));
        if (i&32) {
            if (i&16) Check(dynamic_cast<MotorFallDown&>(*actor.mMotion).mHeading==Scalar(i+9));
            else Check(dynamic_cast<MotorSinkAway&>(*actor.mMotion).mSpeed==Scalar(i+9));
        }
        if (i&64) {
            Check(sim.mEntityPoses.size()==1 && sim.mEntityPoses[0].first.value==i+1);
            Check(sim.mEntityPoses[0].second==s.pose && s.pose.use_count()==2 && s.pose->mScale==Scalar(i+3));
            sim.mEntityPoses.clear();
        } else Check(sim.mEntityPoses.empty());
        if (i&128) {
            Check(actor.mParent.Get()==&actor && actor.mParentBone==int(i%11) && actor.mBone==int(i%7));
            auto v=actor.mAttachedEntities;
            Check(v.size()==3 && v[0].Get()==&actor && !v[1].Get() && v[2].Get()==&actor);
        }
    }
    static void Raw(WriteArchive& a,Entity& e) {
        std::vector<Entity*> v;
        for (auto& link:e.mAttachedEntities) v.push_back(link.Get());
        auto mode=ECollisionTestType(e.mUnknown1D8);
        RRef owner{};
        a.Write(RTYPE_Of<SSTIEntityConstantData>(),&e.mConstant,&owner);
        a.Write(RTYPE_Of<SSTIEntityVariableData>(),&e.mVariable,&owner);
        a.Write(RTYPE_Of<decltype(v)>(),&v,&owner);
        a.Write(RTYPE_Of<AxisAlignedBox>(),&e.mSpatial->bounds,&owner);
        a.Write(RTYPE_Of<ECollisionTestType>(),&mode,&owner);
        for (int n=0;n<4;++n) a.WritePointer({},kTrackOwned,&owner);
    }
    static void Raw(ReadArchive& a,Entity& e) {
        std::vector<Entity*> v;
        ECollisionTestType mode{};
        RRef owner{};
        a.Read(RTYPE_Of<SSTIEntityConstantData>(),&e.mConstant,&owner);
        a.Read(RTYPE_Of<SSTIEntityVariableData>(),&e.mVariable,&owner);
        a.Read(RTYPE_Of<decltype(v)>(),&v,&owner);
        a.Read(RTYPE_Of<AxisAlignedBox>(),&e.mSpatial->bounds,&owner);
        a.Read(RTYPE_Of<ECollisionTestType>(),&mode,&owner);
        Check(int(mode)==e.mUnknown1D8 && v.size()==e.mAttachedEntities.size());
        for (U j=0;j<v.size();++j) Check(v[j]==e.mAttachedEntities[j].Get());
        for (int n=0;n<4;++n) Check(!a.ReadPointer(&owner)->mObj);
    }
    void Save(FILE* f,U i) {
        Entity actor(sim,0x800);
        Populate(actor,i);
        actor.mArmy=i%3?&army:nullptr;
        actor.mConstant.mEntity={i+1};
        actor.mConstant.mUnknown08=i*3+41;
        actor.mLastTick=int(i*7);
        actor.mPendingScale=Scalar(i);
        actor.mPendingCoords.position.x=Scalar(i+1);
        actor.mStatsName=Name(i);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
        RRef owner{};
        auto ref=REF_MakeDynamic(&actor);
        if (i<256) a.WritePointer(ref,kTrackOwned,&owner);
        else {
            SerSaveConstructResult result;
            ref.mType->mSerSaveConstructArgs(&a,&actor,0,&owner,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
            a.PreRegisterOwned(ref);
            ref.mType->mSerSave(&a,&actor,0,&owner);
        }
        a.WritePointer(ref,kTrackUnowned,&owner);
        if (i>=256) Raw(a,actor);
    }
    void Load(FILE* f,U i) {
        std::unique_ptr<Entity> actor;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            a.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            RRef owner{};
            auto* type=RTYPE_Of<Entity>();
            if (i<256) {
                auto* info=a.ReadPointer(&owner);
                Check(info->mObj && info->mType==type);
                info->mState=kTrackOwned;
                actor.reset(static_cast<Entity*>(info->mObj));
            } else {
                SerConstructResult result;
                type->mSerLoadConstruct(&a,0,&owner,&result);
                Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
                actor.reset(static_cast<Entity*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(actor.get()));
                type->mSerLoad(&a,actor.get(),0,&owner);
            }
            Check(a.ReadPointer(&owner)->mObj==actor.get());
            if (i>=256) Raw(a,*actor);
        }
        Check(actor->mSim==&sim && actor->mConstant.mEntity.value==i+1 && actor->mConstant.mUnknown08==i*3+41);
        Check(actor->mLastTick==int(i*7) && actor->mPendingScale==Scalar(i));
        Check(actor->mPendingCoords.position.x==Scalar(i+1) && actor->mStatsName==Name(i));
        Check(actor->mArmy==(i%3?&army:nullptr));
        Verify(*actor,i);
    }
};
} // namespace entityser
int main(int argc,char** argv) {
    return entityser::Run<entityser::Native>(argc>1?std::atoi(argv[1]):512);
}
