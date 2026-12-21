#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/CommandCapture.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "guardser_fixture.h"
#include "gpg/Archive.h"
#include <cstring>

namespace sacrificeser {
using namespace guardser;
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    Unit unit{&sim},target{&sim};
    EAiResult result=AIRESULT_Unknown;
    CUnitCommand cmd;
    static void Init() {
        COMMAND_RegisterActionTasks();
        SER_RunHelpers();
        bptest::Describe<CUnitSacrificeCaptureTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    void Run(FILE* file,U n,bool read) {
        using Task=CUnitSacrificeCaptureTask;
        auto* type=RTYPE_Of<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        alignas(Task) unsigned char buf[sizeof(Task)];
        RRef ref{};
        if (n&1) ref=type->NewRef();
        else {
            std::memset(buf,n&8?0x55:0xaa,sizeof(buf));
            reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
            Check(ref.mObj==buf);
        }
        Check(ref.mObj && ref.mType==type);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==ref.mObj);
        auto& t=*static_cast<Task*>(ref.mObj);
        Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<ECommandEvent>>()).mObj==
              static_cast<Listener<ECommandEvent>*>(&t));
        Check(!t.mUnit && !t.mTarget.Get() && !t.mCommand && !t.mActive);
        Check(!t.mProgress && t.mRequired==1 && t.mRange==10);
        auto fp=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        auto roots={REF_Make(&unit),REF_Make(&sim),REF_Make(&target),REF_Make(&cmd),REF_Make(&result)};
        if (read) {
            BinaryReadArchive a(fp);
            for (auto root:roots) a.PreRegister(root);
            if (n%3) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=n&2?&unit:nullptr;t.mSim=n&4?&sim:nullptr;t.mUnknown24=n%7;
            t.mResultOut=n&8?&result:nullptr;t.mResult=EAiResult(n/3%4);
            t.mCommand=n&16?&cmd:nullptr;
            t.mTarget.Set(n&32?&target:nullptr);t.mActive=n&64;
            t.mProgress=int(n)-128;t.mRequired=int(n)+1;t.mRange=X(n);
            BinaryWriteArchive a(fp);
            for (auto root:roots) a.PreRegisterOwned(root);
            if (n%3) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==(n&2?&unit:nullptr) && t.mSim==(n&4?&sim:nullptr));
        Check(t.mUnknown24==int(n%7) && t.mResultOut==(n&8?&result:nullptr));
        Check(t.mResult==EAiResult(n/3%4));
        Check(t.mCommand==(n&16?&cmd:nullptr) && t.mTarget.Get()==(n&32?&target:nullptr));
        Check(t.mActive==bool(n&64));
        Check(t.mProgress==int(n)-128 && t.mRequired==int(n)+1 && t.mRange==X(n));
        t.mUnit=&unit;t.mResultOut=&result;result=AIRESULT_Unknown;
        t.mUnknown24=0;t.mActive=false;
        if (n&1) ref.Delete();
        else reinterpret_cast<Destroy>(type->mFuncs[5])(&t);
        Check(!target.Entity::mWeakHead && result==AIRESULT_Fail);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace sacrificeser
int main(int argc,char** argv) {
    return sacrificeser::Cases<sacrificeser::Native>(argc,argv,"sacrificeser64.tmp");
}
