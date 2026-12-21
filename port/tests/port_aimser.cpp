#include "../src/moho/AimManipulatorReflect.h"
#include "../src/moho/AniActor.h"
#include "../src/moho/ProjectileBlueprint.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"
#include "blueprint_types.h"
#include "aimser_fixture.h"

namespace aimser {
using namespace Moho;
using namespace gpg;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Native {
    Unit unit;
    Sim sim;
    CAniActor actor;
    UnitWeapon weapon;
    Spec spec;
    RWeaponBlueprint bp{"wpn",&spec};
    RProjectileBlueprint shell{"shell",&spec};
    RProjectileBlueprintPhysics fallback{};
    RType *type,*weak;
    Native() {
        AIM_RegisterReflection();
        AIM_RegisterReflection();
        SER_RunHelpers();
        type=bptest::Describe<CAimManipulator>();
        weak=bptest::Describe<WeakPtr<UnitWeapon>>();
        Check(type->mSerLoad && type->mSerSave && weak->mSerLoad && weak->mSerSave);
        auto ref=type->NewRef();
        Check(ref.mObj && ref.mType==type && REF_UpcastStatic(ref,type).mObj==ref.mObj);
        for (auto r:{REF_MakeDynamic(&bp),REF_MakeDynamic(&shell)})
            Check(REF_UpcastStatic(r,r.mType).mObj==r.mObj);
        ref.Delete();
    }
    template<class A> void Bind(A& a) {
        for (auto r:{REF_MakeDynamic(&unit),REF_MakeDynamic(&sim),REF_MakeDynamic(&actor),
                     REF_MakeDynamic(&weapon),REF_MakeDynamic(&bp),REF_MakeDynamic(&shell)}) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(r);
            else a.PreRegisterOwned(r);
        }
    }
    void Set(CAimManipulator& m,Sample s) {
        m.mController=&actor;
        m.mSim=s.Bit(0,0)?&sim:nullptr;
        m.mEnabled=s.Bit(0,1);m.mSet=s.Bit(0,2);
        m.mPriority=s.Priority(0);
        for (U j=0;j<s.Bones(0);++j) {
            auto bits=s.Data(0,j);
            SAniManipBinding b{s.Index(0,j),static_cast<unsigned short>(bits),short(bits>>16)};
            m.mBones.InsertRange(m.mBones.end(),&b,&b+1);
        }
        m.mUnit.Set(s.Bit(0,3)?&unit:nullptr);
        m.mWeapon.Set(s.Weapon()?&weapon:nullptr);
        m.mLabel=s.Label();
        m.mBlueprint=s.Blueprint()?&bp:nullptr;
        m.mAimEnabled=s.Bit(0,4);m.mFrozen=s.Bit(0,5);
        m.mYaw=s.Number(0);m.mPitch=s.Number(1);m.mAimBone=s.Aim(0);m.mTracking=s.Bit(0,6);
        m.mYawCenter=s.Number(2);m.mYawRange=s.Number(3);m.mYawStep=s.Number(4);
        m.mPitchCenter=s.Number(5);m.mPitchRange=s.Number(6);m.mPitchStep=s.Number(7);
        m.mReady=s.Bit(0,7);m.mResetPoseTime=s.ResetTime();m.mResetPoseTimer=s.ResetTimer();
        m.mYawRotation={s.Number(8),s.Number(9),s.Number(10),s.Number(11)};
        m.mPitchRotation={s.Number(12),s.Number(13),s.Number(14),s.Number(15)};
        m.mHeadingOffset=s.Number(16);
    }
    void CheckCache(CAimManipulator& m,Sample s) {
        auto* expected=s.Weapon()&&s.Projectile()?&shell.mPhysics:(s.Sentinel()?&fallback:nullptr);
        Check(m.mPhysics==expected);
        Emit(m.mPhysics==&shell.mPhysics?2:m.mPhysics!=nullptr);
    }
    void Trace(CAimManipulator& m,Sample s) {
        Check(m.mController==&actor && m.mSim==(s.Bit(0,0)?&sim:nullptr));
        Check(m.mUnit.Get()==(s.Bit(0,3)?&unit:nullptr) && m.mLabel==s.Label());
        Check(m.mBlueprint==(s.Blueprint()?&bp:nullptr));
        Check(m.mSet==s.Bit(0,2) && m.mEnabled==s.Bit(0,1) && m.mPriority==s.Priority(0));
        Check(m.mAimEnabled==s.Bit(0,4) && m.mFrozen==s.Bit(0,5));
        Check(m.mAimBone==s.Aim(0) && m.mTracking==s.Bit(0,6) && m.mReady==s.Bit(0,7));
        Check(m.mResetPoseTime==s.ResetTime() && m.mResetPoseTimer==s.ResetTimer());
        auto& y=m.mYawRotation;
        auto& p=m.mPitchRotation;
        U i=0;
        for (auto v:{m.mYaw,m.mPitch,m.mYawCenter,m.mYawRange,m.mYawStep,m.mPitchCenter,
                     m.mPitchRange,m.mPitchStep,y.w,y.x,y.y,y.z,p.w,p.x,p.y,p.z,m.mHeadingOffset})
            Check(v==s.Number(i++));
        Check(m.mBones.size()==s.Bones(0));
        for (U j=0;j<s.Bones(0);++j) {
            auto& b=m.mBones[j];
            Check(b.index==s.Index(0,j) && (b.flags|(U(b.extra)<<16))==s.Data(0,j));
        }
        auto* slot=static_cast<WeakPtr<UnitWeapon>*>(&m.mWeapon);
        auto* index=weak->IsIndexed();
        Check(index && weak->IsPointer()==index);
        auto ref=index->SubscriptIndex(slot,0);
        auto* w=s.Weapon()?&weapon:nullptr;
        Check(ref.mObj==w && (!w || ref.mType==RTYPE_Of<UnitWeapon>()));
        Check(slot->Get()==w && index->GetCount(slot)==int(s.Weapon()));
        s.CheckLexical(weak->GetLexical({slot,weak}));
        WeakPtr<UnitWeapon> one{},two{};
        one.Set(w);two.Set(w);
        Check(one.Get()==w && two.Get()==w);
        one.UnlinkFromChain();two.UnlinkFromChain();
        Check(!w || w->mWeakHead==slot);
        m.mLink.MoveToTailOf(&actor.mManipulators);
        m.mLink.Unlink();
        m.mBones.ResetStorage();
        Check(!m.mBones.size() && m.mBones.capacity()==2);
    }
    void Save(FILE* f,actorser::Sample row) {
        Sample s(row);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        CAimManipulator m;
        Set(m,s);
        m.mPhysics=s.Sentinel()?&fallback:nullptr;
        weapon.mProjectile=s.Projectile()?&shell:nullptr;
        if (!s.mode) a.Write(type,&m,nullptr);
        else type->mSerSave(&a,&m,0,nullptr);
        CheckCache(m,s);
        a.Write(RTYPE_Of<IAniManipulator>(),&m,nullptr);
        a.Write(weak,&m.mWeapon,nullptr);
        WriteProjectileBlueprint(a,weapon.mProjectile,nullptr);
        WriteWeaponBlueprint(a,m.mBlueprint,nullptr);
        WriteProjectileBlueprint(a,weapon.mProjectile,nullptr);
    }
    void Load(FILE* f,actorser::Sample row) {
        Sample s(row);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        CAimManipulator m;
        m.mPhysics=s.Sentinel()?&fallback:nullptr;
        weapon.mProjectile=s.Projectile()?nullptr:&shell;
        if (!s.mode) a.Read(type,&m,nullptr);
        else type->mSerLoad(&a,&m,0,nullptr);
        CheckCache(m,s);
        Check(weapon.mProjectile==(s.Projectile()?nullptr:&shell));
        Trace(m,s);
        m.mWeapon.Set(s.Weapon()?nullptr:&weapon);
        a.Read(RTYPE_Of<IAniManipulator>(),&m,nullptr);
        a.Read(weak,&m.mWeapon,nullptr);
        Trace(m,s);
        Check(ReadProjectileBlueprint(a,nullptr)==(s.Projectile()?&shell:nullptr));
        Check(ReadWeaponBlueprint(a,nullptr)==(s.Blueprint()?&bp:nullptr));
        Check(ReadProjectileBlueprint(a,nullptr)==(s.Projectile()?&shell:nullptr));
    }
};
} // namespace aimser
int main(int argc,char** argv) { return actorser::Cases<aimser::Native>(argc,argv,"aimser64.tmp"); }
