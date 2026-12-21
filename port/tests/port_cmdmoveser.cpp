#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandMoveReflect.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "cmdmoveser_fixture.h"
#include "gpg/Archive.h"

namespace cmdmoveser {
using namespace Moho;
using namespace gpg;
using Channel=Broadcaster<EAiNavigatorEvent>;
using Entry=Listener<EAiNavigatorEvent>;

template<class T> void Describe() {
    auto* type=bptest::Describe<T>();
    using Place=RRef*(*)(RRef*,void*);
    using Destroy=void(*)(void*);
    RRef ref{};
    alignas(T) unsigned char buf[sizeof(T)];
    reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
    Check(ref.mObj==buf && ref.mType==type);
    auto* obj=static_cast<T*>(ref.mObj);
    Check(REF_UpcastStatic(ref,RTYPE_Of<Entry>()).mObj==static_cast<Entry*>(obj));
    Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<EFormationdStatus>>()).mObj==
          static_cast<Listener<EFormationdStatus>*>(obj));
    Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<ECommandEvent>>()).mObj==
          static_cast<Listener<ECommandEvent>*>(obj));
    reinterpret_cast<Destroy>(type->mFuncs[5])(buf);
}

struct Native {
    Sim sim;
    Unit unit{&sim};
    CUnitCommand cmd;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    RType* moveType=RTYPE_Of<CUnitMoveTask>();
    RType* formType=RTYPE_Of<CUnitFormAndMoveTask>();
    RType* channel=RTYPE_Of<Channel>();
    static void Init() {
        COMMAND_RegisterMoveTasks();
        SER_RunHelpers();
        bptest::Describe<Channel>();
        bptest::Describe<Entry>();
        Describe<CUnitMoveTask>();
        Describe<CUnitFormAndMoveTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    struct Pair {
        RRef first=RTYPE_Of<CUnitMoveTask>()->NewRef();
        RRef second=RTYPE_Of<CUnitFormAndMoveTask>()->NewRef();
        CUnitMoveTask& move=*static_cast<CUnitMoveTask*>(first.mObj);
        CUnitFormAndMoveTask& form=*static_cast<CUnitFormAndMoveTask*>(second.mObj);
        Channel nav;
        ~Pair() { second.Delete();first.Delete();Check(!nav.First()); }
    };
    void Save(FILE* file,U n) {
        Pair pair;
        auto& a=pair.move;
        auto& b=pair.form;
        a.mUnit=b.mUnit=&unit;
        a.mSim=b.mSim=&sim;
        a.mUnknown24=int(n&3);b.mUnknown24=int(n>>1);
        a.mResultOut=&result;
        b.mResultOut=&a.mResult;
        a.mResult=EAiResult(n%4);b.mResult=EAiResult((n+1)%4);
        a.mParent=n&1 ? &parent:nullptr;
        a.mGoal={X(n),Y(n)};b.mGoal={Y(n),X(n)};
        a.mCommand.Set(n&4 ? &cmd:nullptr);
        b.mCommand=n&8 ? &cmd:nullptr;
        a.mAbort=n&1;a.mTransport=n&2;a.mReserved=n&4;
        a.mDone=n&8;a.mFixed=n&16;a.mAdjust=n&32;
        a.mRadiusSquared=Radius(n);b.mDone=n&64;
        if (n&16) pair.nav.Subscribe(a);
        if (n&32) pair.nav.Subscribe(b);
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto ref:{REF_Make(&unit),REF_Make(&sim),REF_Make(&cmd),REF_Make(&parent),
                       REF_Make(&result),pair.first,pair.second})
            w.PreRegisterOwned(ref);
        if (n%3) {
            moveType->mSerSave(&w,&a,0,nullptr);
            formType->mSerSave(&w,&b,0,nullptr);
        } else {
            w.Write(moveType,&a,nullptr);
            w.Write(formType,&b,nullptr);
        }
        w.Write(channel,&pair.nav,nullptr);
    }
    void Load(FILE* file,U n) {
        Pair pair;
        auto& a=pair.move;
        auto& b=pair.form;
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto ref:{REF_Make(&unit),REF_Make(&sim),REF_Make(&cmd),REF_Make(&parent),
                       REF_Make(&result),pair.first,pair.second})
            r.PreRegister(ref);
        if (n%3) {
            moveType->mSerLoad(&r,&a,0,nullptr);
            formType->mSerLoad(&r,&b,0,nullptr);
        } else {
            r.Read(moveType,&a,nullptr);
            r.Read(formType,&b,nullptr);
        }
        Check(a.mUnit==&unit && b.mUnit==&unit && a.mSim==&sim && b.mSim==&sim);
        Check(a.mResultOut==&result && b.mResultOut==&a.mResult);
        Check(a.mParent==(n&1?&parent:nullptr));
        Check(a.mCommand.Get()==(n&4?&cmd:nullptr) && b.mCommand==(n&8?&cmd:nullptr));
        Check(a.mGoal.x==X(n) && a.mGoal.y==Y(n) && b.mGoal.x==Y(n) && b.mGoal.y==X(n));
        Check(a.mAbort==bool(n&1) && a.mTransport==bool(n&2) && a.mReserved==bool(n&4));
        Check(a.mDone==bool(n&8) && a.mFixed==bool(n&16) && a.mAdjust==bool(n&32));
        Check(b.mDone==bool(n&64) && a.mUnknown24==int(n&3) && b.mUnknown24==int(n>>1));
        Check(floats::Bits(a.mRadiusSquared)==(n%17 ? floats::Bits(Radius(n)) : 0x7fc12345u));
        r.Read(channel,&pair.nav,nullptr);
        auto* entry=pair.nav.First();
        if (n&16) { Check(entry==static_cast<Entry*>(&a));entry=pair.nav.Next(*entry); }
        if (n&32) { Check(entry==static_cast<Entry*>(&b));entry=pair.nav.Next(*entry); }
        Check(!entry);
    }
};
} // namespace cmdmoveser
int main(int argc,char** argv) {
    return cmdmoveser::Cases<cmdmoveser::Native>(argc,argv,"cmdmoveser64.tmp");
}
