#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandDispatchImpl.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "cmdbuild_fixture.h"
#include "gpg/Archive.h"

namespace cmdbuild {
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    Unit unit{&sim};
    Entity attached{&sim};
    CUnitCommandQueue normal{&unit},alternate{&unit};
    CUnitCommandIL immediate{&unit};
    EAiResult output=AIRESULT_Unknown;
    RType* type=RTYPE_Of<CUnitGetBuiltTask>();
    Native() {
        unit.mCommandQueue=&normal;
        unit.mAlternateQueue=&alternate;
        unit.mCommandIL=&immediate;
    }
    static void Init() {
        COMMAND_RegisterBuildTasks();
        SER_RunHelpers();
        bptest::Describe<CCommandTask>();
        auto* t=bptest::Describe<CUnitGetBuiltTask>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        RRef ref{};
        alignas(CUnitGetBuiltTask) unsigned char buffer[sizeof(CUnitGetBuiltTask)];
        reinterpret_cast<Place>(t->mFuncs[3])(&ref,buffer);
        Check(ref.mObj==buffer && ref.mType==t);
        reinterpret_cast<Destroy>(t->mFuncs[5])(buffer);
    }
    static void Finish() {
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CommandTaskInstanceCount());
    }
    void RunBuild(U n) {
        auto a=CreateCommandDispatch(unit,n%2 ? &alternate:nullptr);
        auto b=CreateCommandILDispatch(unit);
        auto* parent=static_cast<IAiCommandDispatchImpl*>(a.get());
        Check(parent->mQueue==(n%2?&alternate:&normal));
        auto* thread=parent->mThread;
        auto* child=dynamic_cast<CUnitGetBuiltTask*>(thread->mTaskTop);
        Check(child && child->mResultOut==&parent->mResult && child->mOwned);
        auto execute=[&] {
            int ret=child->Execute();
            State(ret,child->mUnknown24);
        };
        // Opaque non-null marker. The game only tests presence here.
        alignas(std::max_align_t) unsigned char motion[16]{};
        unit.mUnitMotion=n%3 ? reinterpret_cast<CUnitMotion*>(motion):nullptr;
        Check(unit.HasUnitMotion()==bool(n%3));
        unit.mParent.Set(n%5 ? &attached:nullptr);
        unit.mVariable.mUnknown114=true;
        execute();
        unit.mVariable.mUnknown114=false;
        execute();
        unit.mUnitMotion=nullptr;
        execute();
        unit.mParent.Set(nullptr);
        execute();
        child->mUnknown24=2;
        execute();
        sim.mTaskStage.Tick();
        Check(thread->mTaskTop==parent && thread->mWaiting);
        a.reset();
        b.reset();
        sim.mTaskStage.Tick();
        Check(sim.mTaskStage.mRunning.Empty() && sim.mTaskStage.mWaiting.Empty());
    }
    void Save(FILE* f,U n) {
        auto ref=type->NewRef();
        auto* t=static_cast<CUnitGetBuiltTask*>(ref.mObj);
        t->mUnit=n&1?&unit:nullptr;
        t->mSim=n&2?&sim:nullptr;
        t->mUnknown24=int(n%3);
        t->mResultOut=n%3==2 ? &output:n%3==1 ? &t->mResult:nullptr;
        t->mResult=EAiResult(Result(n));
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_Make(&unit));
        a.PreRegisterOwned(REF_Make(&sim));
        a.PreRegisterOwned(REF_Make(&output));
        if (n%4==0) a.Write(type,t,nullptr);
        else if (n%4!=3) type->mSerSave(&a,t,0,nullptr);
        else RTYPE_Of<CCommandTask>()->mSerSave(&a,t,0,nullptr);
        ref.Delete();
    }
    void Load(FILE* f,U n) {
        auto ref=type->NewRef();
        auto* t=static_cast<CUnitGetBuiltTask*>(ref.mObj);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_Make(&unit));
        a.PreRegister(REF_Make(&sim));
        a.PreRegister(REF_Make(&output));
        if (n%4==0) a.Read(type,t,nullptr);
        else if (n%4!=3) type->mSerLoad(&a,t,0,nullptr);
        else RTYPE_Of<CCommandTask>()->mSerLoad(&a,t,0,nullptr);
        Check(t->mUnit==(n&1 ? &unit:nullptr) && t->mSim==(n&2 ? &sim:nullptr));
        Check(t->mUnknown24==int(n%3) && int(t->mResult)==Result(n));
        Check(t->mResultOut==(n%3==2 ? &output:n%3==1 ? &t->mResult:nullptr));
        ref.Delete();
    }
};
} // namespace cmdbuild

int main(int argc,char** argv) {
    return cmdbuild::Cases<cmdbuild::Native>(argc>1?std::atoi(argv[1]):256,"cmdbuild64.tmp");
}
