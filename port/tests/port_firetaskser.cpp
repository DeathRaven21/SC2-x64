#include "../src/moho/FireWeaponReflect.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "blueprint_types.h"
#include "cmdactionser_fixture.h"

namespace firetaskser {
using namespace Moho;
using namespace gpg;
using anires::Check;
using anires::U;
struct Native {
    Unit unit{nullptr};
    UnitWeapon weapon;
    RType* type=RTYPE_Of<CFireWeaponTask>();
    static void Init() {
        FIRETASK_RegisterReflection();
        SER_RunHelpers();
        auto* t=bptest::Describe<CFireWeaponTask>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        RRef ref{};
        alignas(CFireWeaponTask) unsigned char storage[sizeof(CFireWeaponTask)];
        auto place=reinterpret_cast<Place>(t->mFuncs[3]);
        place(&ref,nullptr);
        Check(!ref.mObj && ref.mType==t);
        place(&ref,storage);
        Check(ref.mObj==storage && ref.mType==t && CFireWeaponTask::InstanceCount()==1);
        reinterpret_cast<Destroy>(t->mFuncs[5])(storage);
        Check(!CFireWeaponTask::InstanceCount());
    }
    static void Finish() { Check(!CFireWeaponTask::InstanceCount() && !TaskInstanceCount()); }
    CFireWeaponTask* New() {
        auto ref=type->NewRef();
        auto* task=static_cast<CFireWeaponTask*>(ref.mObj);
        Check(task && ref.mType==type && !task->mUnit && !task->mWeapon && !task->mTicks);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CTask>()).mObj==static_cast<CTask*>(task));
        return task;
    }
    void Save(FILE* f,U n) {
        CTaskStage stage;
        auto* task=New();
        task->mUnit=n&4?&unit:nullptr;
        task->mWeapon=n&8?&weapon:nullptr;
        task->mTicks=int(0x9e3779b9u*n);
        if (n&16) {
            auto* thread=stage.NewThread(task,false);
            thread->mPending=int(n%7);
            if (n&32) thread->StartWaiting();
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto root:{REF_Make(&unit),REF_Make(&weapon),REF_Make(&stage)}) a.PreRegisterOwned(root);
        if (n%4<2) {
            a.PreRegisterOwned(REF_Make(task));
            if (n%4) type->mSerSave(&a,task,0,nullptr);
            else a.Write(type,task,nullptr);
        }
        RRef owner{};
        if (n%4==2) WriteOwnedFireTask(a,task,&owner);
        a.Write(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        if (n%4==3) WriteOwnedFireTask(a,task,&owner);
        if (n&64) a.WritePointer(REF_Make(task),kTrackUnowned,&owner);
        else WriteOwnedFireTask(a,nullptr,&owner);
        Check(!a.mResets);
        stage.DestroyThreads();
        Check(!weapon.mTask);
        weapon.mTask.reset();
        Check(CFireWeaponTask::InstanceCount()==1);
        weapon.mTask.reset(task);
        weapon.mTask.reset();
        Check(!CFireWeaponTask::InstanceCount());
    }
    void Load(FILE* f,U n) {
        CTaskStage stage;
        CFireWeaponTask* task=nullptr;
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto root:{REF_Make(&unit),REF_Make(&weapon),REF_Make(&stage)}) a.PreRegister(root);
        if (n%4<2) {
            task=New();
            a.PreRegister(REF_Make(task));
            if (n%4) type->mSerLoad(&a,task,0,nullptr);
            else a.Read(type,task,nullptr);
        }
        RRef owner{};
        if (n%4==2) ReadOwnedFireTask(a,task,&owner);
        a.Read(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        if (n%4==3) ReadOwnedFireTask(a,task,&owner);
        Check(task && CFireWeaponTask::InstanceCount()==1);
        auto* alias=task;
        if (n&64) {
            auto* ref=a.ReadPointer(&owner);
            Check(ref->mState==kTrackOwned);
            alias=static_cast<CFireWeaponTask*>(ref->mObj);
        } else ReadOwnedFireTask(a,alias,&owner);
        Check(alias==(n&64?task:nullptr));
        Check(task->mUnit==(n&4?&unit:nullptr) && task->mWeapon==(n&8?&weapon:nullptr));
        Check(task->mTicks==int(0x9e3779b9u*n));
        auto* thread=task->mThread;
        Check(bool(thread)==bool(n&16));
        if (thread) {
            Check(thread->mStage==&stage && thread->mTaskTop==task && !task->mOwned);
            Check(thread->mWaiting==bool(n&32) && thread->mPending==int(n%7));
        }
        stage.DestroyThreads();
        RRef{task,type}.Delete();
    }
};
} // namespace firetaskser
int main(int argc,char** argv) {
    return cmdactionser::Cases<firetaskser::Native>(argc,argv,"firetaskser64.tmp");
}
