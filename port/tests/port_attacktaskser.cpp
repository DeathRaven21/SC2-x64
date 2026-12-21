#include "../src/moho/CommandAttackArchive.h"
#include "../src/moho/CommandAttack.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandMeleeAttack.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "blueprint_types.h"
#include "cmdactionser_fixture.h"

namespace attacktaskser {
using namespace Moho;
using namespace gpg;
using namespace cmdactionser;
using Ranged=CUnitAttackTargetTask;
using Melee=CUnitMeleeAttackTargetTask;

template<class T> void Describe() {
    RType* type=bptest::Describe<T>();
    alignas(T) unsigned char storage[sizeof(T)];
    auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
    RRef ref{};
    place(&ref,nullptr);
    Check(!ref.mObj && ref.mType==type);
    place(&ref,storage);
    auto* task=static_cast<T*>(ref.mObj);
    Check(ref.mObj==storage && ref.mType==type && !task->mUnit && task->mFirst);
    Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<EAiAttackerEvent>>()).mObj==
          static_cast<Listener<EAiAttackerEvent>*>(task));
    Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<ECommandEvent>>()).mObj==
          static_cast<Listener<ECommandEvent>*>(task));
    reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(storage);
}

struct Native {
    Sim sim;
    Unit unit{&sim},target{&sim};
    CUnitCommand cmd;
    UnitWeapon weapon;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    Broadcaster<EAiAttackerEvent> attack;
    Broadcaster<ECommandEvent> command;
    static void Init() {
        COMMAND_RegisterAttackTasks();
        SER_RunHelpers();
        Describe<Ranged>();
        Describe<Melee>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    template<class T> void Drop(T& t) {
        // No live weapon or occupancy grid in this archive-only test.
        if constexpr (std::is_same_v<T,Ranged>) t.mWeapon=nullptr;
        else t.mReserved=false;
        RRef{&t,RTYPE_Of<T>()}.Delete();
        Check(!attack.First() && !command.First() && !target.Entity::mWeakHead);
    }
    template<class T> void SaveTask(FILE* file,U i) {
        const U n=i*0x9e3779b9u,mode=(i/2)%5;
        auto* type=RTYPE_Of<T>();
        auto ref=type->NewRef();
        auto& t=*static_cast<T*>(ref.mObj);
        t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=int(i%7);
        t.mResultOut=&result;t.mResult=EAiResult(i%4);
        t.mParent=n&2?&parent:nullptr;
        t.mCommand=n&4?&cmd:nullptr;
        t.mTarget.mType=int(i%3);
        t.mTarget.mEntity.Set(n&8?&target:nullptr);
        t.mTarget.mPosition={X(i),-1,3};
        t.mTarget.mBone=int(i%9)-1;
        t.mTarget.mMobile=n&16;
        t.mPosition={-X(i),9,.5f};
        t.mMobile=n&32;t.mFormation=n&64;t.mFirst=n&128;
        if constexpr (std::is_same_v<T,Ranged>) t.mWeapon=n&256?&weapon:nullptr;
        else {
            t.mCell={std::int16_t(n),std::int16_t(n>>16)};
            t.mReserved=n&256;
        }
        if (n&512) attack.Subscribe(t);
        if (n&1024) command.Subscribe(t);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&weapon),REF_Make(&parent),REF_Make(&result)})
            a.PreRegisterOwned(root);
        RRef owner{};
        if (mode<3) {
            a.PreRegisterOwned(ref);
            if (mode==0) a.Write(type,&t,nullptr);
            else type->mSerSave(&a,&t,0,nullptr);
        } else if (mode==3) a.WritePointer(ref,kTrackOwned,&owner);
        a.Write(RTYPE_Of<decltype(attack)>(),&attack,nullptr);
        a.Write(RTYPE_Of<decltype(command)>(),&command,nullptr);
        if (mode==4) a.WritePointer(ref,kTrackOwned,&owner);
        Drop(t);
    }
    template<class T> void LoadTask(FILE* file,U i) {
        const U n=i*0x9e3779b9u,mode=(i/2)%5;
        auto* type=RTYPE_Of<T>();
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&weapon),REF_Make(&parent),REF_Make(&result)})
            a.PreRegister(root);
        T* task=nullptr;
        RRef owner{};
        auto owned=[&] {
            auto* p=a.ReadPointer(&owner);
            Check(p->mObj && p->mType==type);
            p->mState=kTrackOwned;
            task=static_cast<T*>(p->mObj);
        };
        if (mode<3) {
            auto ref=type->NewRef();
            task=static_cast<T*>(ref.mObj);
            a.PreRegister(ref);
            if (mode==0) a.Read(type,task,nullptr);
            else type->mSerLoad(&a,task,0,nullptr);
        } else if (mode==3) owned();
        a.Read(RTYPE_Of<decltype(attack)>(),&attack,nullptr);
        a.Read(RTYPE_Of<decltype(command)>(),&command,nullptr);
        if (mode==4) owned();
        auto& t=*task;
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(i%7));
        Check(t.mResultOut==&result && t.mResult==EAiResult(i%4));
        Check(t.mParent==(n&2?&parent:nullptr) && t.mCommand==(n&4?&cmd:nullptr));
        Check(t.mTarget.mType==int(i%3) && t.mTarget.mEntity.Get()==(n&8?&target:nullptr));
        Check(t.mTarget.mPosition.x==X(i) && t.mTarget.mPosition.y==-1 && t.mTarget.mPosition.z==3);
        Check(t.mTarget.mBone==int(i%9)-1 && t.mTarget.mMobile==bool(n&16));
        Check(t.mPosition.x==-X(i) && t.mPosition.y==9 && t.mPosition.z==.5f);
        Check(t.mMobile==bool(n&32) && t.mFormation==bool(n&64) && t.mFirst==bool(n&128));
        if constexpr (std::is_same_v<T,Ranged>) Check(t.mWeapon==(n&256?&weapon:nullptr));
        else Check(t.mCell.x==std::int16_t(n) && t.mCell.z==std::int16_t(n>>16) && t.mReserved==bool(n&256));
        Check(attack.First()==(n&512?task:nullptr) && command.First()==(n&1024?task:nullptr));
        Drop(t);
    }
    void Save(FILE* file,U i) {
        if (i%2) SaveTask<Melee>(file,i); else SaveTask<Ranged>(file,i);
    }
    void Load(FILE* file,U i) {
        if (i%2) LoadTask<Melee>(file,i); else LoadTask<Ranged>(file,i);
    }
};
} // namespace attacktaskser
int main(int argc,char** argv) {
    return cmdactionser::Cases<attacktaskser::Native>(argc,argv,"attacktaskser64.tmp");
}
