#include "../src/moho/CommandCallTransport.h"
#include "../src/moho/CommandCallLandTransport.h"
#include "../src/moho/CommandTransportReflect.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "calltransser_fixture.h"
#include "gpg/Archive.h"
#include <cstring>
#include <type_traits>

namespace calltransser {
using namespace Moho;
using namespace gpg;
static VTransform Pose(U n,U i) {
    return {{Component(n,i),Component(n,i+1),Component(n,i+2),Component(n,i+3)},
            {Component(n,i+4),Component(n,i+5),Component(n,i+6)}};
}
static bool Same(const VTransform& a,const VTransform& b) {
    static_assert(sizeof(a)==7*sizeof(float));
    return !std::memcmp(&a,&b,sizeof(a));
}

struct Native {
    Sim sim;
    Unit unit{&sim},carrier{&sim};
    EAiResult result=AIRESULT_Unknown;
    static void Init() {
        COMMAND_RegisterTransportTasks();
        SER_RunHelpers();
        bptest::Describe<CUnitCallTransport>();
        bptest::Describe<CUnitCallLandTransport>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    template<class Task> void Run(FILE* file,U n,bool read) {
        constexpr bool land=std::is_same_v<Task,CUnitCallLandTransport>;
        auto* type=RTYPE_Of<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        alignas(Task) unsigned char buf[sizeof(Task)];
        RRef ref{};
        if (n&2) ref=type->NewRef();
        else {
            std::memset(buf,n&8?0x55:0xaa,sizeof(buf));
            reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
            Check(ref.mObj==buf);
        }
        Check(ref.mObj && ref.mType==type);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==ref.mObj);
        auto& t=*static_cast<Task*>(ref.mObj);
        const VTransform identity{{1,0,0,0},{}};
        Check(!t.mUnit && !t.mCarrier.Get() && !t.mBoarded && !t.mTime);
        Check(Same(t.mStart,identity) && Same(t.mEnd,identity));
        if constexpr (land) Check(!t.mReserved);
        else Check(!t.mRetries);
        auto fp=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        auto roots={REF_Make(&unit),REF_Make(&sim),REF_Make(&carrier),REF_Make(&result)};
        if (read) {
            BinaryReadArchive a(fp);
            for (auto root:roots) a.PreRegister(root);
            if (n%3) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=n&4?&unit:nullptr;t.mSim=n&8?&sim:nullptr;t.mUnknown24=n%5;
            t.mResultOut=n&16?&result:nullptr;t.mResult=EAiResult(n/3%4);
            t.mCarrier.Set(n&32?&carrier:nullptr);
            t.mBoarded=n&64;t.mTime=Time(n);t.mStart=Pose(n,0);t.mEnd=Pose(n,7);
            if constexpr (land) t.mReserved=n&128;
            else t.mRetries=Retries(n);
            BinaryWriteArchive a(fp);
            for (auto root:roots) a.PreRegisterOwned(root);
            if (n%3) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==(n&4?&unit:nullptr) && t.mSim==(n&8?&sim:nullptr));
        Check(t.mUnknown24==int(n%5) && t.mResultOut==(n&16?&result:nullptr));
        Check(t.mResult==EAiResult(n/3%4) && t.mCarrier.Get()==(n&32?&carrier:nullptr));
        Check(t.mBoarded==bool(n&64) && floats::Bits(t.mTime)==floats::Bits(Time(n)));
        Check(Same(t.mStart,Pose(n,0)) && Same(t.mEnd,Pose(n,7)));
        if constexpr (land) Check(t.mReserved==bool(n&128));
        else Check(t.mRetries==Retries(n));
        // The x86 destructor requires a passenger and result slot. Avoid issuing cancellation
        // orders or releasing an area while testing the archive in isolation.
        t.mUnit=&unit;t.mResultOut=&result;t.mBoarded=true;result=AIRESULT_Unknown;
        if constexpr (land) t.mReserved=false;
        if (n&2) ref.Delete();
        else reinterpret_cast<Destroy>(type->mFuncs[5])(&t);
        Check(!carrier.IUnit::mWeakHead && result==AIRESULT_Success);
    }
    void Save(FILE* file,U n) {
        if (n&1) Run<CUnitCallLandTransport>(file,n,false);
        else Run<CUnitCallTransport>(file,n,false);
    }
    void Load(FILE* file,U n) {
        if (n&1) Run<CUnitCallLandTransport>(file,n,true);
        else Run<CUnitCallTransport>(file,n,true);
    }
};
} // namespace calltransser
int main(int argc,char** argv) {
    return calltransser::Cases<calltransser::Native>(argc,argv,"calltransser64.tmp");
}
