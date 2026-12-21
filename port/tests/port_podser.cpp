#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandPod.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "guardser_fixture.h"
#include "gpg/Archive.h"

namespace podser {
using namespace guardser;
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
    Check(!obj->mParent && !obj->mPlatform.Get());
    Check(REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==buf);
    reinterpret_cast<Destroy>(type->mFuncs[5])(buf);
}

struct Native {
    Sim sim;
    Unit unit{&sim},target{&sim};
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    RType* types[2]{RTYPE_Of<CUnitPodAssist>(),RTYPE_Of<CUnitPodDock>()};
    static void Init() {
        COMMAND_RegisterPodTasks();
        SER_RunHelpers();
        Describe<CUnitPodAssist>();
        Describe<CUnitPodDock>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    template<class T> void Fields(T& t,U n,bool reading) {
        U b=Pattern(n);
        auto field=[&](auto& dst,auto value) {
            if (reading) Check(dst==value);
            else dst=value;
        };
        auto weak=[&](auto& dst,auto* value) {
            if (reading) Check(dst.Get()==value);
            else dst.Set(value);
        };
        field(t.mUnit,&unit);field(t.mSim,&sim);field(t.mUnknown24,int(n%7));
        field(t.mResultOut,&result);field(t.mResult,EAiResult(n%4));
        field(t.mParent,b&1?&parent:nullptr);weak(t.mPlatform,b&2?&target:nullptr);
    }
    void Visit(RRef ref,U n,bool reading) {
        if (Kind(n)) Fields(*static_cast<CUnitPodDock*>(ref.mObj),n,reading);
        else Fields(*static_cast<CUnitPodAssist*>(ref.mObj),n,reading);
    }
    void Drop(RRef ref) {
        ref.Delete();
        Check(!target.IUnit::mWeakHead && !target.Entity::mWeakHead);
    }
    void Save(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        Visit(ref,n,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),
                        REF_Make(&parent),REF_Make(&result)}) a.PreRegisterOwned(root);
        if (Mode(n)) type->mSerSave(&a,ref.mObj,0,nullptr);
        else a.Write(type,ref.mObj,nullptr);
        Drop(ref);
    }
    void Load(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),
                        REF_Make(&parent),REF_Make(&result)}) a.PreRegister(root);
        if (Mode(n)) type->mSerLoad(&a,ref.mObj,0,nullptr);
        else a.Read(type,ref.mObj,nullptr);
        Visit(ref,n,true);
        Drop(ref);
    }
};
} // namespace podser
int main(int argc,char** argv) {
    return podser::Cases<podser::Native>(argc,argv,"podser64.tmp");
}
