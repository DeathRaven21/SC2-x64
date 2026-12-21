#include "../src/moho/AttackerTaskReflect.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/Unit.h"
#include "../src/moho/RWeakPtrType.h"
#include "blueprint_types.h"
#include "cmdactionser_fixture.h"

namespace attacktasks {
using namespace Moho;
using namespace gpg;
using anires::Check;
using anires::U;
using Shot=ManyToOneBroadcaster<EProjectileImpactEvent>;
using Beam=ManyToOneBroadcaster<ECollisionBeamEvent>;

struct Native {
    CAiAttackerImpl owner;
    Unit unit;
    UnitWeapon weapon;
    static void Init() {
        ATTACKER_RegisterTasks();
        SER_RunHelpers();
        auto* e=static_cast<REnumType*>(bptest::Describe<ECollisionBeamEvent>());
        std::printf("%s",e->mPrefix);
        for (auto& v:e->mEnums) std::printf(" %d:%s",v.mValue,v.mName);
        std::puts("");
        bptest::Describe<Beam>();
        bptest::Describe<Beam::Recipient>();
        bptest::Describe<Shot>();
        bptest::Describe<Shot::Recipient>();
        auto* driver=bptest::Describe<LAiAttackerImpl>();
        auto* task=bptest::Describe<CAcquireTargetTask>();
        for (auto* t:{driver,task}) {
            using Place=RRef*(*)(RRef*,void*);
            using Destroy=void(*)(void*);
            alignas(CAcquireTargetTask) unsigned char buf[sizeof(CAcquireTargetTask)];
            RRef ref{};
            auto place=reinterpret_cast<Place>(t->mFuncs[3]);
            place(&ref,nullptr);
            Check(!ref.mObj && ref.mType==t);
            place(&ref,buf);
            Check(ref.mObj==buf && ref.mType==t);
            auto* obj=static_cast<CAcquireTargetTask*>(ref.mObj);
            if (t==task) {
                Check(REF_UpcastStatic(ref,RTYPE_Of<CTask>()).mObj==static_cast<CTask*>(obj));
                Check(REF_UpcastStatic(ref,RTYPE_Of<Shot::Recipient>()).mObj==static_cast<Shot::Recipient*>(obj));
                Check(REF_UpcastStatic(ref,RTYPE_Of<Beam::Recipient>()).mObj==static_cast<Beam::Recipient*>(obj));
            }
            reinterpret_cast<Destroy>(t->mFuncs[5])(buf);
        }
    }
    static void Finish() { Check(!CAcquireTargetTask::InstanceCount() && !LAiAttackerImpl::InstanceCount()); }
    template<class A> void BindRoots(A& a) {
        for (auto ref:{REF_Make(&owner),REF_Make(&unit),REF_Make(&weapon)}) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(ref);
            else a.PreRegisterOwned(ref);
        }
    }
    template<class T> static T* New() {
        auto ref=RTYPE_Of<T>()->NewRef();
        Check(ref.mObj && ref.mType==RTYPE_Of<T>());
        return static_cast<T*>(ref.mObj);
    }
    void Save(FILE* f,U n) {
        auto* d=New<LAiAttackerImpl>();
        auto* t=New<CAcquireTargetTask>();
        Shot projectile;
        Beam ray;
        RRef ref{};
        d->mAttacker=n&4?&owner:nullptr;
        t->mWeapon=n&8?&weapon:nullptr;
        t->mAttacker=n&16?&owner:nullptr;
        t->mUnit=n&32?&unit:nullptr;
        if (n&64) projectile.Set(t);
        if (n&128) ray.Set(t);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        BindRoots(a);
        if (n&256) RTYPE_Of<LAiAttackerImpl>()->mSerSave(&a,d,0,nullptr);
        else a.Write(RTYPE_Of<LAiAttackerImpl>(),d,nullptr);
        if (n%4<2) {
            a.PreRegisterOwned(REF_Make(t));
            auto* type=RTYPE_Of<CAcquireTargetTask>();
            if (n%4) type->mSerSave(&a,t,0,nullptr);
            else a.Write(type,t,nullptr);
        }
        if (n%4==2) WriteOwnedAcquisition(a,t,&ref);
        a.Write(RTYPE_Of<Shot>(),&projectile,nullptr);
        a.Write(RTYPE_Of<Beam>(),&ray,nullptr);
        if (n%4==3) WriteOwnedAcquisition(a,t,&ref);
        WriteOwnedAcquisition(a,nullptr,&ref);
        RWeakPtrType<CAcquireTargetTask>::WriteTarget(&a,n&256?t:nullptr,&ref);
        WriteConcreteAttacker(a,d->mAttacker,&ref);
        Check(!a.mResets);
        REF_Make(d).Delete();
        REF_Make(t).Delete();
        Check(!projectile.Get() && !ray.Get());
    }
    void Load(FILE* f,U n) {
        auto* d=New<LAiAttackerImpl>();
        CAcquireTargetTask* t=nullptr;
        Shot projectile;
        Beam ray;
        RRef ref{};
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        BindRoots(a);
        if (n&256) RTYPE_Of<LAiAttackerImpl>()->mSerLoad(&a,d,0,nullptr);
        else a.Read(RTYPE_Of<LAiAttackerImpl>(),d,nullptr);
        if (n%4<2) {
            t=New<CAcquireTargetTask>();
            a.PreRegister(REF_Make(t));
            auto* type=RTYPE_Of<CAcquireTargetTask>();
            if (n%4) type->mSerLoad(&a,t,0,nullptr);
            else a.Read(type,t,nullptr);
        }
        if (n%4==2) ReadOwnedAcquisition(a,t,&ref);
        a.Read(RTYPE_Of<Shot>(),&projectile,nullptr);
        a.Read(RTYPE_Of<Beam>(),&ray,nullptr);
        if (n%4==3) ReadOwnedAcquisition(a,t,&ref);
        auto* empty=t;
        ReadOwnedAcquisition(a,empty,&ref);
        Check(RWeakPtrType<CAcquireTargetTask>::ReadTarget(&a,&ref)==(n&256?t:nullptr));
        Check(ReadConcreteAttacker(a,&ref)==d->mAttacker);
        Check(REF_UpcastStatic(REF_MakeDynamic(t),RTYPE_Of<CAcquireTargetTask>()).mObj==t);
        Check(!empty && t && d->mAttacker==(n&4?&owner:nullptr));
        Check(t->mWeapon==(n&8?&weapon:nullptr) && t->mAttacker==(n&16?&owner:nullptr));
        Check(t->mUnit==(n&32?&unit:nullptr));
        Check(projectile.Get()==(n&64?t:nullptr) && ray.Get()==(n&128?t:nullptr));
        REF_Make(d).Delete();
        REF_Make(t).Delete();
        Check(!projectile.Get() && !ray.Get());
    }
};
} // namespace attacktasks

int main(int argc,char** argv) {
    return cmdactionser::Cases<attacktasks::Native>(argc,argv,"attacktasks64.tmp");
}
