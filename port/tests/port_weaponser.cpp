#include "weapon_archive.h"
#include "../src/moho/AttackerTypes.h"
#include "../src/moho/FireWeaponReflect.h"
#include "weaponser_fixture.h"

namespace weaponser {
using namespace weapon64;
struct Native : World {
    CAiAttackerImpl attacker;
    RType* type=RTYPE_Of<UnitWeapon>();
    static void Init() {
        UNITWEAPON_RegisterReflection();
        UNITWEAPON_RegisterReflection();
        SER_RunHelpers();
        auto* t=bptest::Describe<UnitWeapon>();
        Check(t->mSerLoadConstruct && t->mSerLoad && t->mSerSave && t->mFuncs[2]);
        reinterpret_cast<void(*)(void*)>(t->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!CFireWeaponTask::InstanceCount()); }
    template<class A> void Roots(A& a,CTaskStage& stage) {
        Bind(a);
        for (auto ref:{REF_Make(&attacker),REF_Make(&stage)}) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        }
    }
    void Done(CTaskStage& stage,UnitWeapon* w,U n) {
        stage.DestroyThreads();
        if (n&1) delete static_cast<CScriptObject*>(w);
        else RRef{w,type}.Delete();
        Check(!CFireWeaponTask::InstanceCount());
    }
    void Assign(UnitWeapon& w,const Sample& s,CTaskStage& stage) {
        w.mSet=s.Has(4);
        w.mSim=s.Has(0)?&sim:nullptr;
        w.mBlueprint=s.Has(1)?&bp:nullptr;
        w.mProjectile=s.Has(2)?&shell:nullptr;
        w.mAttacker=s.Has(3)?&attacker:nullptr;
        w.mUnit=s.Has(4)?&unit:nullptr;
        w.mAttributes.mBlueprint=s.Has(6)?&bp:nullptr;
        w.mAttributes.mDamage=s.damage;
        w.mAttributes.mDamageType="Laser";
        w.mIndex=s.slot;w.mAimBone=s.bone;
        w.mEnabled=s.Has(3);w.mAimLabel=s.label;
        w.mTarget.mType=s.target;w.mTarget.mEntity.Set(s.target==1?&victim:nullptr);
        w.mTarget.mPosition={-1.25f,2.5f,s.speed};w.mTarget.mBone=s.bone;w.mTarget.mMobile=s.Has(1);
        if (s.Has(5)) {
            w.mTask=std::make_unique<CFireWeaponTask>(w);
            w.mTask->mTicks=s.Ticks();
            if (s.Has(6)) {
                auto* thread=stage.NewThread(w.mTask.get(),false);
                thread->mPending=int(s.n%9);
                if (s.Has(7)) thread->StartWaiting();
            }
        }
        w.mAimReady=s.Has(4);
        if (s.Has(0)) w.mTargetRestrictDisallow.mSet.Add(s.n%181);
        if (s.Has(1)) w.mTargetRestrictOnlyAllow.mSet.Add(s.n%112);
        w.mFlags7C=s.policy;w.mFiringRandomness=s.randomness;
        w.mTargetPriorities.resize(s.priorities);
        for (U i=0;i<s.priorities;++i) w.mTargetPriorities[i].mSet.Add(41*i+s.n%29);
        w.mBlackList.resize(s.black);
        for (U i=0;i<s.black;++i) {
            w.mBlackList[i].mEntity.Set(i%2?&unit:&victim);
            w.mBlackList[i].mTicks=int(s.n-i);
        }
        w.mMissCount=s.misses;w.mHasFiringSolution=s.Has(5);w.mTrajectoryClear=s.Has(7);
        w.mAimDirection={.5f,-.125f,1};w.mAimSpeed=s.speed;w.mAimCounter=s.counter;
    }
    void Verify(UnitWeapon& w,const Sample& s,CTaskStage& stage) {
        Check(w.mSet==s.Has(4));
        Check(w.mSim==(s.Has(0)?&sim:nullptr));
        Check(w.mBlueprint==(s.Has(1)?&bp:nullptr));
        Check(w.mProjectile==(s.Has(2)?&shell:nullptr));
        Check(w.mAttacker==(s.Has(3)?&attacker:nullptr));
        Check(w.mUnit==(s.Has(4)?&unit:nullptr));
        Check(w.mAttributes.mBlueprint==(s.Has(6)?&bp:nullptr) && w.mAttributes.mDamage==s.damage);
        Check(w.mAttributes.mDamageType=="Laser" && w.mAimLabel==s.label);
        Check(w.mIndex==s.slot && w.mAimBone==s.bone);
        Check(w.mEnabled==s.Has(3) && w.mAimReady==s.Has(4));
        Check(w.mTarget.mType==int(s.target) && w.mTarget.mEntity.Get()==(s.target==1?&victim:nullptr));
        Check(floats::Bits(w.mTarget.mPosition.z)==floats::Bits(s.speed) && w.mTarget.mMobile==s.Has(1));
        Check(w.mTargetRestrictDisallow.mSet.Contains(s.n%181)==s.Has(0));
        Check(w.mTargetRestrictOnlyAllow.mSet.Contains(s.n%112)==s.Has(1));
        Check(w.mTargetPriorities.size()==s.priorities && w.mBlackList.size()==s.black);
        for (U i=0;i<s.priorities;++i) Check(w.mTargetPriorities[i].mSet.Contains(41*i+s.n%29));
        for (U i=0;i<s.black;++i) {
            Check(w.mBlackList[i].mEntity.Get()==(i%2?&unit:&victim));
            Check(w.mBlackList[i].mTicks==int(s.n-i));
        }
        Check(w.mFlags7C==s.policy && floats::Bits(w.mFiringRandomness)==floats::Bits(s.randomness));
        Check(w.mMissCount==s.misses && floats::Bits(w.mAimSpeed)==floats::Bits(s.speed) && w.mAimCounter==s.counter);
        Check(w.mHasFiringSolution==s.Has(5) && w.mTrajectoryClear==s.Has(7));
        Check(w.mAimDirection.x==.5f && w.mAimDirection.y==-.125f && w.mAimDirection.z==1);
        Check(bool(w.mTask)==s.Has(5) && CFireWeaponTask::InstanceCount()==int(s.Has(5)));
        if (auto* t=w.mTask.get()) {
            Check(t->mUnit==w.mUnit && t->mWeapon==&w && t->mTicks==s.Ticks());
            Check(bool(t->mThread)==s.Has(6));
            if (auto* thread=t->mThread) {
                Check(thread->mStage==&stage && thread->mTaskTop==t && !t->mOwned);
                Check(thread->mPending==int(s.n%9) && thread->mWaiting==s.Has(7));
            }
        }
    }
    void Save(FILE* f,U n) {
        Sample s(n);
        CTaskStage stage;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Roots(a,stage);
        auto* w=NewWeapon();
        RRef owner{};
        Assign(*w,s,stage);
        if (!s.Dynamic()) {
            a.PreRegisterOwned(REF_Make(w));
            if (!s.mode) a.Write(type,w,nullptr);
            else type->mSerSave(&a,w,0,nullptr);
        } else {
            if (s.mode==6) a.WritePointer(REF_Make(w),kTrackUnowned,&owner);
            a.WritePointer(REF_Make(w),kTrackOwned,&owner);
        }
        a.Write(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        WriteAttacker(a,w->mAttacker,&owner);
        WriteOwnedFireTask(a,nullptr,&owner);
        Check(!a.mResets);
        Done(stage,w,n);
    }
    void Load(FILE* f,U n) {
        Sample s(n);
        CTaskStage stage;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Roots(a,stage);
        UnitWeapon* w=nullptr;
        RRef owner{};
        if (!s.Dynamic()) {
            w=NewWeapon();
            a.PreRegister(REF_Make(w));
            w->mTask=std::make_unique<CFireWeaponTask>();
            if (!s.mode) a.Read(type,w,nullptr);
            else type->mSerLoad(&a,w,0,nullptr);
        } else {
            if (s.mode==6) w=static_cast<UnitWeapon*>(a.ReadPointer(&owner)->mObj);
            auto* info=a.ReadPointer(&owner);
            Check(info->mObj && info->mType==type && (!w || w==info->mObj));
            info->mState=kTrackOwned;w=static_cast<UnitWeapon*>(info->mObj);
        }
        a.Read(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        Verify(*w,s,stage);
        IAiAttacker* alias=&attacker;
        ReadAttacker(a,alias,&owner);
        Check(alias==w->mAttacker);
        auto extra=std::make_unique<CFireWeaponTask>();
        CFireWeaponTask* next=nullptr;
        ReadOwnedFireTask(a,next,&owner);extra.reset(next);
        Check(!extra);
        Done(stage,w,n);
        Check(!static_cast<Entity&>(unit).mWeakHead && !victim.mWeakHead);
    }
};
} // namespace weaponser
int main(int argc,char** argv) {
    return cmdactionser::Cases<weaponser::Native>(argc,argv,"weaponser64.tmp");
}
