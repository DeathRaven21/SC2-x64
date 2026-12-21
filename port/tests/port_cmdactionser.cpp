#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandFire.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/RWeakPtrType.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "blueprint_types.h"
#include "cmdactionser_fixture.h"

namespace cmdactionser {
using namespace Moho;
using namespace gpg;

template<class T> void Describe() {
    auto* type=bptest::Describe<T>();
    using Place=RRef*(*)(RRef*,void*);
    using Destroy=void(*)(void*);
    RRef ref{};
    alignas(T) unsigned char buf[sizeof(T)];
    reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
    Check(ref.mObj==buf && ref.mType==type);
    auto* obj=static_cast<T*>(ref.mObj);
    Check(obj->mUnit==nullptr && obj->mResultOut==nullptr);
    reinterpret_cast<Destroy>(type->mFuncs[5])(buf);
}

struct Native {
    Sim sim;
    Unit unit{&sim},target{&sim};
    CUnitCommand cmd;
    UnitWeapon weapon;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    RType* types[3]{RTYPE_Of<CUnitFireAtTask>(),RTYPE_Of<CUnitResurrectTask>(),RTYPE_Of<CUnitOpenVendorTask>()};
    static void Init() {
        COMMAND_RegisterActionTasks();
        SER_RunHelpers();
        Describe<CUnitFireAtTask>();
        Describe<CUnitResurrectTask>();
        Describe<CUnitOpenVendorTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    template<class T> void Fill(T& t,U n) {
        t.mCommand=(n&1)?&cmd:nullptr;
        t.mTarget.Set(n&2?&target:nullptr);
    }
    void Fill(CUnitFireAtTask& t,U n) {
        t.mParent=n&1?&parent:nullptr;
        t.mTarget.mType=int(n%4);
        t.mTarget.mEntity.Set(n&2?&target:nullptr);
        t.mTarget.mPosition={X(n),-1,3};
        t.mTarget.mBone=int(n%8)-1;
        t.mTarget.mMobile=n&8;
        t.mWeapon=n&4?&weapon:nullptr;
        t.mSilo=ESiloType(Silo(n));
    }
    template<class T> void Verify(T& t,U n) {
        Check(t.mCommand==(n&1?&cmd:nullptr) && t.mTarget.Get()==(n&2?&target:nullptr));
    }
    void Verify(CUnitFireAtTask& t,U n) {
        Check(t.mParent==(n&1?&parent:nullptr));
        Check(t.mTarget.mType==int(n%4) && t.mTarget.mEntity.Get()==(n&2?&target:nullptr));
        Check(t.mTarget.mPosition.x==X(n) && t.mTarget.mPosition.y==-1 && t.mTarget.mPosition.z==3);
        Check(t.mTarget.mBone==int(n%8)-1 && t.mTarget.mMobile==bool(n&8));
        Check(t.mWeapon==(n&4?&weapon:nullptr) && t.mSilo==Silo(n));
    }
    void Save(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        auto& t=*static_cast<CCommandTask*>(ref.mObj);
        t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=int(n%5);
        t.mResultOut=&result;t.mResult=EAiResult(n%4);
        switch (Kind(n)) {
        case 0: Fill(static_cast<CUnitFireAtTask&>(t),n);break;
        case 1: Fill(static_cast<CUnitResurrectTask&>(t),n);break;
        case 2: Fill(static_cast<CUnitOpenVendorTask&>(t),n);break;
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&weapon),REF_Make(&parent),REF_Make(&result)})
            a.PreRegisterOwned(root);
        if (Mode(n)) type->mSerSave(&a,&t,0,nullptr);
        else a.Write(type,&t,nullptr);
        RRef owner{};
        WriteUnitWeapon(a,n&16?&weapon:nullptr,&owner);
        a.WritePointer(REF_Make(n&8 ? &result : nullptr),kTrackUnowned,&owner);
        RTYPE_Of<CUnitGetBuiltTask>()->mSerSave(&a,&parent,0,nullptr);
        ref.Delete();
        Check(!target.IUnit::mWeakHead && !target.Entity::mWeakHead);
    }
    void Load(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        auto& t=*static_cast<CCommandTask*>(ref.mObj);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&weapon),REF_Make(&parent),REF_Make(&result)})
            a.PreRegister(root);
        if (Mode(n)) type->mSerLoad(&a,&t,0,nullptr);
        else a.Read(type,&t,nullptr);
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(n%5));
        Check(t.mResultOut==&result && t.mResult==EAiResult(n%4));
        switch (Kind(n)) {
        case 0: Verify(static_cast<CUnitFireAtTask&>(t),n);break;
        case 1: Verify(static_cast<CUnitResurrectTask&>(t),n);break;
        case 2: Verify(static_cast<CUnitOpenVendorTask&>(t),n);break;
        }
        RRef owner{};
        UnitWeapon* out=nullptr;
        ReadUnitWeapon(a,out,&owner);
        Check(out==(n&16?&weapon:nullptr));
        Check(RWeakPtrType<EAiResult>::ReadTarget(&a,&owner)==(n&8?&result:nullptr));
        RTYPE_Of<CUnitGetBuiltTask>()->mSerLoad(&a,&parent,0,nullptr);
        ref.Delete();
        Check(!target.IUnit::mWeakHead && !target.Entity::mWeakHead);
    }
};
} // namespace cmdactionser
int main(int argc,char** argv) {
    return cmdactionser::Cases<cmdactionser::Native>(argc,argv,"cmdactionser64.tmp");
}
