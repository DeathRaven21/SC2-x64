#include "../src/moho/CommandRefuel.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "guardser_fixture.h"
#include "gpg/Archive.h"
#include <cstring>

namespace refuelser {
using namespace guardser;
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    Unit unit{&sim},platform{&sim};
    EAiResult result=AIRESULT_Unknown;
    Native() { unit.mVariable.mUnknown115=platform.mVariable.mUnknown115=true; }
    static void Init() {
        COMMAND_RegisterRefuelTask();
        SER_RunHelpers();
        bptest::Describe<CUnitRefuel>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    void Run(FILE* file,U n,bool read) {
        using Task=CUnitRefuel;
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
        Check(!t.mUnit && !t.mPlatform.Get() && !t.mReserved && !t.mCarrier);
        auto fp=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        auto roots={REF_Make(&unit),REF_Make(&sim),REF_Make(&platform),REF_Make(&result)};
        if (read) {
            BinaryReadArchive a(fp);
            for (auto root:roots) a.PreRegister(root);
            if (n%3) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=n&2?&unit:nullptr;t.mSim=n&4?&sim:nullptr;t.mUnknown24=n%7;
            t.mResultOut=n&8?&result:nullptr;t.mResult=EAiResult(n/3%4);
            t.mPlatform.Set(n&16?&platform:nullptr);t.mReserved=n&32;t.mCarrier=n&64;
            BinaryWriteArchive a(fp);
            for (auto root:roots) a.PreRegisterOwned(root);
            if (n%3) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==(n&2?&unit:nullptr) && t.mSim==(n&4?&sim:nullptr));
        Check(t.mUnknown24==int(n%7) && t.mResultOut==(n&8?&result:nullptr));
        Check(t.mResult==EAiResult(n/3%4) && t.mPlatform.Get()==(n&16?&platform:nullptr));
        Check(t.mReserved==bool(n&32) && t.mCarrier==bool(n&64));
        t.mUnit=&unit;t.mResultOut=&result;result=AIRESULT_Unknown;
        unit.mUnitVariable.mUnknown20=(1ll<<31)|(1ll<<33);
        if (n&1) ref.Delete();
        else reinterpret_cast<Destroy>(type->mFuncs[5])(&t);
        Check(!platform.IUnit::mWeakHead && result==AIRESULT_Success && !unit.mUnitVariable.mUnknown20);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace refuelser
int main(int argc,char** argv) {
    return refuelser::Cases<refuelser::Native>(argc,argv,"refuelser64.tmp");
}
