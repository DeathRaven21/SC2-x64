#include "projser_fixture.h"
#include "../src/moho/ProjectileArchive.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/RWeakPtrType.h"
#include "gpg/Archive.h"
#include "../src/moho/ProjectileBlueprint.h"

namespace projser {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Spec spec;
    RProjectileBlueprint bp{"shell",&spec};
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    Army army;
    Entity actors[2];
    RWeaponBlueprint weaponBP{"trigger",&spec};
    CAiAttackerImpl attacker;
    UnitWeapon weapon;
    CAcquireTargetTask receiver;
    Native() {
        PROJECTILE_RegisterArchive();
        PROJECTILE_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        sim.mOccupancy=&map;
        for (U j=0;j<2;++j) actors[j].mConstant.mEntity.value=100+j;
        Check(RTYPE_Of<Projectile>()->mVersion==1);
    }
    template<class T> static void Field(T& actual,T value,bool read) {
        if (read) Check(actual==value);
        else actual=value;
    }
    void Values(Projectile& s,const Data& d,bool read) {
        Field(s.mConstant.mEntity.value,d.Id(),read);
        if (!read) {
            s.mUnknown1D8=COLLISIONTEST_Projectile;
            if (d.i%5) {
                s.mConstant.mBlueprint=&bp;
                s.mAttributes.mBlueprint=&bp;
            }
            if (d.Listen()) s.Set(&receiver);
        } else {
            Check(s.GetClass()==RTYPE_Of<Projectile>() && s.mSim==&sim);
            Check(s.mAttributes.mBlueprint==(d.i%5?&bp:nullptr));
            Check(s.GetProjectileBlueprint()==s.mAttributes.mBlueprint);
            Check(s.Channel::Get()==(d.Listen()?&receiver:nullptr));
        }
        auto& a=s.mAttributes;
        auto& t=s.mTarget;
        U k=d.i;
        auto vector=[&](Vector3& v) {
            Field(v.x,Scalar(k++),read);
            Field(v.y,Scalar(k++),read);
            Field(v.z,Scalar(k++),read);
        };
        for (Vector3* v:{&s.mGravity,&s.mPendingVelocity,&s.mImpactPosition,&s.mTargetPosition,
                         &s.mRotationalVelocity,&s.mScaleVelocity,&s.mVelocity,&s.mZigZag}) vector(*v);
        for (float* x:{&s.mBounceVelDamp,&s.mImpactTime,&s.mDamage,&s.mDamageRadius,&s.mAcceleration,
                       &s.mAssignedDamage,&s.mMaxSpeed,&s.mTurnRate,&a.mMaxZigZag,&a.mZigZagFrequency,
                       &a.mDetonateAboveHeight,&a.mDetonateBelowHeight}) Field(*x,Scalar(k++),read);
        vector(t.mPosition);
        k=0;
        for (int* x:{&s.mExpirationTick,&s.mBounceCount,&s.mBounces,&s.mNextZigZag,&t.mBone})
            Field(*x,int(d.Integer(k++)),read);
        k=0;
        for (auto* x:{&s.mImpactEntity,&s.mLauncher,&t.mEntity}) {
            U n=d.Link(k++);
            Entity* expected=n?&actors[n-1]:nullptr;
            if (read) Check(x->Get()==expected);
            else x->Set(expected);
        }
        Field(s.mDamageType,d.DamageType(),read);
        Field(s.mImpactKind,int(d.Impact()),read);
        k=0;
        for (bool* x:{&s.mCollideFriendly,&s.mCollideProjectile,&s.mDestroyOnWater,&s.mCollideSurface,
                      &s.mCollideEntity,&s.mUnderwater,&s.mLeadTarget,&s.mHasPendingVelocity,
                      &s.mStayUnderwater,&s.mStayUpright,&s.mTrackTarget,&s.mGroundTarget,
                      &s.mVelocityAlign,&t.mMobile}) {
            Field(*x,d.Flag(k) && (!read || k!=1 || d.Version()>0),read);
            ++k;
        }
        Field(t.mType,int(d.TargetType()),read);
    }
    using Channel=ManyToOneBroadcaster<EProjectileImpactEvent>;
    void Notify(Projectile& s,const Data& d) {
        weapon.mBlueprint=&weaponBP;
        weaponBP.mReTargetOnMiss=true;
        receiver.mWeapon=&weapon;
        receiver.mAttacker=&attacker;
        weapon.mMissCount=7;
        attacker.mRetryTicks=11;
        s.Notify(EProjectileImpactEvent(d.i&1?0:2));
        Check(weapon.mMissCount==(d.Listen()?0:7));
        Check(attacker.mRetryTicks==(d.Listen()?0:11));
        receiver.mWeapon=nullptr;
        receiver.mAttacker=nullptr;
        Channel first,second;
        first.Set(&receiver);
        second.Set(&receiver);
        first.Set(nullptr);
        Check(second.Get()==&receiver);
        second.Set(nullptr);
        Check(s.Channel::Get()==(d.Listen()?&receiver:nullptr));
    }
    static void Extras(WriteArchive& a,Projectile& s) {
        RRef owner{};
        RWeakPtrType<Channel::Recipient>::WriteTarget(&a,s.Channel::Get(),&owner);
        a.Write(RTYPE_Of<Channel>(),static_cast<Channel*>(&s),&owner);
        a.Write(RTYPE_Of<CProjectileAttributes>(),&s.mAttributes,&owner);
        EImpactType impact=EImpactType(s.mImpactKind);
        a.Write(RTYPE_Of<EImpactType>(),&impact,&owner);
    }
    static void Extras(ReadArchive& a,Projectile& s) {
        RRef owner{};
        Check(RWeakPtrType<Channel::Recipient>::ReadTarget(&a,&owner)==s.Channel::Get());
        a.Read(RTYPE_Of<Channel>(),static_cast<Channel*>(&s),&owner);
        a.Read(RTYPE_Of<CProjectileAttributes>(),&s.mAttributes,&owner);
        EImpactType impact{};
        a.Read(RTYPE_Of<EImpactType>(),&impact,&owner);
        Check(impact==s.mImpactKind);
    }
    void Save(FILE* f,U i) {
        Data d{i};
        Projectile s(sim);
        Values(s,d,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        a.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
        for (auto& actor:actors) a.PreRegisterOwned(REF_MakeDynamic(&actor));
        a.PreRegisterOwned(REF_MakeDynamic(&receiver));
        a.PreRegisterOwned(REF_MakeDynamic(&bp));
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
        Check(!Projectile::InstanceCount());
        {
            std::unique_ptr<Projectile> shot;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            a.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            for (auto& actor:actors) a.PreRegister(REF_MakeDynamic(&actor));
            a.PreRegister(REF_MakeDynamic(&receiver));
            a.PreRegister(REF_MakeDynamic(&bp));
            auto* type=RTYPE_Of<Projectile>();
            RRef owner{};
            if (i%3==1) {
                auto* info=a.ReadPointer(&owner);
                Check(info->mObj && info->mType==type);
                info->mState=kTrackOwned;
                shot.reset(static_cast<Projectile*>(info->mObj));
            } else {
                SerConstructResult result;
                type->mSerLoadConstruct(&a,d.Version(),&owner,&result);
                Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
                shot.reset(static_cast<Projectile*>(result.mObj));
                a.PreRegister(REF_MakeDynamic(shot.get()));
                type->mSerLoad(&a,shot.get(),d.Version(),&owner);
                Values(*shot,d,true);
                Extras(a,*shot);
            }
            Values(*shot,d,true);
            Notify(*shot,d);
        }
        Check(!Projectile::InstanceCount());
    }
};
} // namespace projser
int main(int argc,char** argv) {
    return entityser::Run<projser::Native>(argc>1?std::atoi(argv[1]):512);
}
