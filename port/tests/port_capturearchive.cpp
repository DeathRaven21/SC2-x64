#include "../src/moho/CommandActionReflect.h"
#include "../src/moho/CommandCapture.h"
#include "../src/moho/CommandReclaim.h"
#include "../src/moho/RWeakPtrType.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "capturearchive_fixture.h"

namespace capturearchive {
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
    CEconomy economy;
    EAiResult result=AIRESULT_Unknown;
    RType* types[2]{RTYPE_Of<CUnitCaptureTask>(),RTYPE_Of<CUnitReclaimTask>()};
    static void Init() {
        COMMAND_RegisterActionTasks();
        SER_RunHelpers();
        Describe<CUnitCaptureTask>();
        Describe<CUnitReclaimTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    template<class T> void State(T& t,U n,bool read) {
        if (!read) {
            t.mCommand=(n&1)?&cmd:nullptr;
            t.mTarget.Set(n&2?&target:nullptr);
            t.mActive=bool(n&4);
        }
        Check(t.mCommand==(n&1?&cmd:nullptr) && t.mTarget.Get()==(n&2?&target:nullptr));
        Check(t.mActive==bool(n&4));
        if constexpr (std::is_same_v<T,CUnitCaptureTask>) {
            if (!read) {
                t.mProgress=int(n)-128;
                t.mRequired=int(n)+1;
                t.mRange=X(n);
            }
            Check(t.mProgress==int(n)-128 && t.mRequired==int(n)+1 && t.mRange==X(n));
        } else {
            if (!read) {
                t.mPositionOnly=bool(n&8);
                t.mPosition={X(n),-1,3};
                if (n&16) t.mRequest=std::make_unique<CEconRequest>(economy,SEconValue{});
                t.mIncrement=X(n+1);
                for (U i=0;i<3;++i) {
                    t.mYield[i]=X(n+i+2);
                    if (t.mRequest) {
                        t.mRequest->mRequested[i]=X(n+i+5);
                        t.mRequest->mAvailable[i]=X(n+i+8);
                    }
                }
            }
            Check(t.mPositionOnly==bool(n&8));
            Check(t.mPosition.x==X(n) && t.mPosition.y==-1 && t.mPosition.z==3);
            Check(bool(t.mRequest)==bool(n&16) && t.mIncrement==X(n+1));
            for (U i=0;i<3;++i) {
                Check(t.mYield[i]==X(n+i+2));
                if (t.mRequest)
                    Check(t.mRequest->mRequested[i]==X(n+i+5) && t.mRequest->mAvailable[i]==X(n+i+8));
            }
        }
    }
    void Clear(CCommandTask& t,U n) {
        t.mUnknown24=0;
        if (Kind(n)) static_cast<CUnitReclaimTask&>(t).mActive=false;
        else static_cast<CUnitCaptureTask&>(t).mActive=false;
    }
    void Save(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        auto& t=*static_cast<CCommandTask*>(ref.mObj);
        t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=int(n%5);
        t.mResultOut=&result;t.mResult=EAiResult(n%4);
        if (Kind(n)) State(static_cast<CUnitReclaimTask&>(t),n,false);
        else State(static_cast<CUnitCaptureTask&>(t),n,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&result)})
            a.PreRegisterOwned(root);
        if (Mode(n)) type->mSerSave(&a,&t,0,nullptr);
        else a.Write(type,&t,nullptr);
        Clear(t,n);
        ref.Delete();
        Check(!target.IUnit::mWeakHead && !target.Entity::mWeakHead);
    }
    void Load(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        auto& t=*static_cast<CCommandTask*>(ref.mObj);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&result)})
            a.PreRegister(root);
        if (Mode(n)) type->mSerLoad(&a,&t,0,nullptr);
        else a.Read(type,&t,nullptr);
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(n%5));
        Check(t.mResultOut==&result && t.mResult==EAiResult(n%4));
        if (Kind(n)) State(static_cast<CUnitReclaimTask&>(t),n,true);
        else State(static_cast<CUnitCaptureTask&>(t),n,true);
        Clear(t,n);
        ref.Delete();
        Check(!target.IUnit::mWeakHead && !target.Entity::mWeakHead);
    }
};
} // namespace capturearchive
int main(int argc,char** argv) {
    return capturearchive::Cases<capturearchive::Native>(argc,argv,"capturearchive64.tmp");
}
