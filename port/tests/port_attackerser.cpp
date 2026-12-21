#include "weapon_archive.h"
#include "../src/moho/AttackerArchive.h"
#include "../src/moho/AttackerTaskReflect.h"
#include "../src/moho/AniManipulatorFields.h"
#include "attackerser_fixture.h"

namespace attackerser {
using namespace weapon64;
using Shot=ManyToOneBroadcaster<EProjectileImpactEvent>;
struct Native : World {
    RType* type=RTYPE_Of<CAiAttackerImpl>();
    static void Init() {
        ATTACKER_RegisterReflection();
        ATTACKER_RegisterReflection();
        SER_RunHelpers();
        auto* t=bptest::Describe<CAiAttackerImpl>();
        Check(t->mSerLoadConstruct && t->mSerLoad && t->mSerSave && t->mFuncs[2]);
        reinterpret_cast<void(*)(void*)>(t->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!TaskInstanceCount() && !TaskThreadInstanceCount()); }
    CAiAttackerImpl* New() {
        SerConstructResult result;
        type->mSerLoadConstruct(nullptr,0,nullptr,&result);
        Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
        return static_cast<CAiAttackerImpl*>(result.mObj);
    }
    static UnitWeapon* W(CAiAttackerImpl& p,U i) { return i<p.mWeapons.size()?p.mWeapons[i].get():nullptr; }
    static CAcquireTargetTask* First(CAiAttackerImpl& p) {
        return p.mTargetTasks.empty()?nullptr:p.mTargetTasks.front().get();
    }
    static CTaskThread* Thread(CTaskStage& stage,CTask& task,bool owns,const Sample& s,U i) {
        auto* thread=stage.NewThread(&task,owns);
        thread->mPending=int(s.Ticks(i));
        if (s.Waiting(i)) thread->StartWaiting();
        return thread;
    }
    void Populate(CAiAttackerImpl& p,const Sample& s,CTaskStage& army) {
        p.mUnit=s.HasUnit()?&unit:nullptr;
        p.mRetryTicks=s.Retry();
        p.mDesired.mType=int(s.type);
        p.mDesired.mEntity.Set(s.type==1?&victim:nullptr);
        p.mDesired.mPosition={2.5f,s.Amount(0),7};
        p.mDesired.mBone=int(s.n%17);p.mDesired.mMobile=s.n&1;
        p.mEvent=EAiAttackerEvent(s.Event());p.mEnabled=s.Enabled();p.mMelee=s.Melee();
        p.mWeapons.resize(s.weapons);
        p.mTargetTasks.resize(s.tasks);
        for (U i=0;i<s.weapons;++i) if (s.HasWeapon(i)) {
            p.mWeapons[i].reset(NewWeapon());
            auto& w=*p.mWeapons[i];
            w.mSim=&sim;w.mBlueprint=&bp;w.mProjectile=&shell;w.mAttacker=&p;w.mUnit=p.mUnit;
            w.mAttributes.mBlueprint=&bp;w.mAttributes.mDamage=s.Amount(i);
            w.mIndex=int(i+1);w.mMissCount=int(i);w.mAimCounter=s.n;
            w.mEnabled=s.Enabled();w.mAimReady=true;
            w.mAimDirection={0,0,1};w.mAimSpeed=10;
            if (s.Fire(i)) {
                w.mTask=std::make_unique<CFireWeaponTask>(w);
                w.mTask->mTicks=int(s.n);
                Thread(p.mStage,*w.mTask,false,s,i);
            }
        }
        p.mPrimary=W(p,s.primary);
        for (U i=0;i<s.tasks;++i) if (s.HasTask(i)) {
            auto t=std::make_unique<CAcquireTargetTask>(&p,W(p,s.Slot(i)));
            t->mUnit=p.mUnit;
            Thread(p.mStage,*t,false,s,i+5);
            p.mTargetTasks[i]=std::move(t);
        }
        if (s.Driver()) {
            auto* driver=new LAiAttackerImpl(&p);
            p.mThread.Set(Thread(army,*driver,true,s,11));
        }
    }
    static void CheckThread(CTask& t,CTaskStage& stage,bool owned,const Sample& s,U i) {
        auto* thread=t.mThread;
        Check(thread && thread->mStage==&stage && thread->mTaskTop==&t && t.mOwned==owned);
        Check(thread->mWaiting==s.Waiting(i) && thread->mPending==int(s.Ticks(i))-!s.Waiting(i));
    }
    void Verify(CAiAttackerImpl& p,const Sample& s,CTaskStage& army) {
        auto* owner=s.HasUnit()?&unit:nullptr;
        Check(p.mUnit==owner && p.mPrimary==W(p,s.primary));
        Check(p.mRetryTicks==s.Retry() && U(p.mEvent)==s.Event());
        Check(p.mEnabled==s.Enabled() && p.mMelee==s.Melee());
        Check(p.mDesired.mType==int(s.type) && p.mDesired.mEntity.Get()==(s.type==1?&victim:nullptr));
        Check(p.mDesired.mPosition.y==s.Amount(0) && p.mDesired.mBone==int(s.n%17) && p.mDesired.mMobile==(s.n&1));
        Check(p.mWeapons.size()==s.weapons && p.mTargetTasks.size()==s.tasks);
        p.mStage.Tick();army.Tick();
        for (U i=0;i<s.weapons;++i) {
            auto* w=W(p,i);Check(bool(w)==s.HasWeapon(i));
            if (!w) continue;
            Check(w->mSim==&sim && w->mBlueprint==&bp && w->mProjectile==&shell);
            Check(w->mAttacker==&p && w->mUnit==owner && w->mAttributes.mDamage==s.Amount(i));
            auto* f=w->mTask.get();Check(bool(f)==s.Fire(i));
            if (f) {
                Check(f->mUnit==owner && f->mWeapon==w && f->mTicks==int(s.n));
                CheckThread(*f,p.mStage,false,s,i);
            }
        }
        for (U i=0;i<s.tasks;++i) {
            auto* t=p.mTargetTasks[i].get();Check(bool(t)==s.HasTask(i));
            if (!t) continue;
            Check(t->mWeapon==W(p,s.Slot(i)) && t->mAttacker==&p && t->mUnit==owner);
            CheckThread(*t,p.mStage,false,s,i+5);
        }
        auto* thread=p.mThread.Get();Check(bool(thread)==s.Driver());
        if (thread) {
            auto* d=dynamic_cast<LAiAttackerImpl*>(thread->mTaskTop);Check(d && d->mAttacker==&p);
            CheckThread(*d,army,true,s,11);
        }
    }
    void Done(CAiAttackerImpl* p,CTaskStage& army,Shot& listener,const Sample& s) {
        if (s.n&16) army.DestroyThreads();
        RRef{p,type}.Delete();
        Check(!listener.Get());
        if (!(s.n&16)) army.DestroyThreads();
        Check(!CFireWeaponTask::InstanceCount() && !CAcquireTargetTask::InstanceCount() &&
              !LAiAttackerImpl::InstanceCount());
    }
    void Save(FILE* file,U n) {
        Sample s(n);
        auto* p=New();
        CTaskStage army;
        Shot listener;
        RRef owner{};
        Populate(*p,s,army);
        listener.Set(First(*p));
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Bind(a);
        a.PreRegisterOwned(REF_Make(&army));
        if (!s.Dynamic()) a.PreRegisterOwned(REF_Make(p));
        if (s.ArmyFirst()) a.Write(RTYPE_Of<CTaskStage>(),&army,nullptr);
        if (s.ListenerFirst()) a.Write(RTYPE_Of<Shot>(),&listener,nullptr);
        if (s.Dynamic()) a.WritePointer(REF_Make(p),kTrackOwned,&owner);
        else if (!s.mode) a.Write(type,p,nullptr);
        else type->mSerSave(&a,p,0,nullptr);
        if (!s.ArmyFirst()) a.Write(RTYPE_Of<CTaskStage>(),&army,nullptr);
        if (!s.ListenerFirst()) a.Write(RTYPE_Of<Shot>(),&listener,nullptr);
        ani_fields::Field<Broadcaster<EAiAttackerEvent>>(a,*p);
        ani_fields::Field<IAiAttacker>(a,*p);
        ani_fields::Field(a,p->mDesired);
        ani_fields::Field(a,p->mEvent);
        WriteConcreteAttacker(a,p,&owner);
        {
            LAiAttackerImpl driver(p);
            RTYPE_Of<LAiAttackerImpl>()->mSerSave(&a,&driver,0,nullptr);
        }
        a.WritePointer(REF_Make(static_cast<UnitWeapon*>(nullptr)),kTrackOwned,&owner);
        Check(!a.mResets);
        Done(p,army,listener,s);
    }
    void Load(FILE* file,U n) {
        Sample s(n);
        CTaskStage army;
        Shot listener;
        RRef owner{};
        CAiAttackerImpl* p=nullptr;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Bind(a);
        a.PreRegister(REF_Make(&army));
        if (!s.Dynamic()) {
            p=New();
            a.PreRegister(REF_Make(p));
            if (n&16) { p->mWeapons.resize(5);p->mTargetTasks.resize(6); }
        }
        if (s.ArmyFirst()) a.Read(RTYPE_Of<CTaskStage>(),&army,nullptr);
        if (s.ListenerFirst()) a.Read(RTYPE_Of<Shot>(),&listener,nullptr);
        if (s.Dynamic()) {
            auto* info=a.ReadPointer(&owner);
            Check(info->mObj && info->mType==type);
            info->mState=kTrackOwned;p=static_cast<CAiAttackerImpl*>(info->mObj);
        } else if (!s.mode) a.Read(type,p,nullptr);
        else type->mSerLoad(&a,p,0,nullptr);
        if (!s.ArmyFirst()) a.Read(RTYPE_Of<CTaskStage>(),&army,nullptr);
        if (!s.ListenerFirst()) a.Read(RTYPE_Of<Shot>(),&listener,nullptr);
        ani_fields::Field<Broadcaster<EAiAttackerEvent>>(a,*p);
        ani_fields::Field<IAiAttacker>(a,*p);
        ani_fields::Field(a,p->mDesired);
        ani_fields::Field(a,p->mEvent);
        Check(ReadConcreteAttacker(a,&owner)==p);
        {
            LAiAttackerImpl driver;
            RTYPE_Of<LAiAttackerImpl>()->mSerLoad(&a,&driver,0,nullptr);
            Check(driver.mAttacker==p);
        }
        Check(!a.ReadPointer(&owner)->mObj);
        Check(listener.Get()==First(*p));
        Verify(*p,s,army);
        Done(p,army,listener,s);
        Check(!victim.mWeakHead);
    }
};
} // namespace attackerser
int main(int argc,char** argv) {
    return cmdactionser::Cases<attackerser::Native>(argc,argv,"attackerser64.tmp");
}
