#include "../src/moho/CommandAssistMove.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandTransportReflect.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "cmdassistser_fixture.h"
#include "gpg/Archive.h"
#include <cstring>

namespace cmdassistser {
using namespace Moho;
using namespace gpg;
using Task=CUnitAssistMoveTask;

struct Native {
    Sim sim;
    Unit unit{&sim};
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    RType* type=RTYPE_Of<Task>();
    static void Init() {
        COMMAND_RegisterTransportTasks();
        SER_RunHelpers();
        auto* type=bptest::Describe<Task>();
        using Place=RRef*(*)(RRef*,void*);
        using Destroy=void(*)(void*);
        RRef ref{};
        alignas(Task) unsigned char buf[sizeof(Task)];
        reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
        Check(ref.mObj==buf && ref.mType==type);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==buf);
        reinterpret_cast<Destroy>(type->mFuncs[5])(buf);
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    static NavigationGoal Goal(U n) {
        NavigationGoal g{{int(Cell(n,0)),int(Cell(n,1)),int(Cell(n,2)),int(Cell(n,3))},
                         {int(Cell(n,4)),int(Cell(n,5)),int(Cell(n,6)),int(Cell(n,7))}};
        g.layer=ELayer(Cell(n,8));return g;
    }
    void Save(FILE* file,U n) {
        auto ref=type->NewRef();
        auto& t=*static_cast<Task*>(ref.mObj);
        t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=int(n%5);
        t.mResultOut=&result;t.mResult=EAiResult(n%4);
        t.mParent=n&1?&parent:nullptr;
        t.mGoal=Goal(n);t.mCenter={X(n),-1,Y(n)};t.mPathPending=n&2;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&sim),REF_Make(&parent),REF_Make(&result)})
            a.PreRegisterOwned(root);
        if (n%5) type->mSerSave(&a,&t,0,nullptr);
        else a.Write(type,&t,nullptr);
        RRef owner{};
        a.Write(RTYPE_Of<NavigationGoal>(),&t.mGoal,&owner);
        ref.Delete();
    }
    void Load(FILE* file,U n) {
        auto ref=type->NewRef();
        auto& t=*static_cast<Task*>(ref.mObj);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&sim),REF_Make(&parent),REF_Make(&result)})
            a.PreRegister(root);
        if (n%5) type->mSerLoad(&a,&t,0,nullptr);
        else a.Read(type,&t,nullptr);
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(n%5));
        Check(t.mResultOut==&result && t.mResult==EAiResult(n%4));
        Check(t.mParent==(n&1?&parent:nullptr));
        Check(t.mPathPending==bool(n&2));
        Check(t.mCenter.x==X(n) && t.mCenter.y==-1 && t.mCenter.z==Y(n));
        RRef owner{};
        auto expected=Goal(n);
        NavigationGoal goal{};
        a.Read(RTYPE_Of<NavigationGoal>(),&goal,&owner);
        Check(!std::memcmp(&expected,&goal,sizeof(goal)) && !std::memcmp(&t.mGoal,&goal,sizeof(goal)));
        if (n%5==0) Check(t.Execute()==3 && t.mUnknown24==1);
        if (n%5==4) Check(t.Execute()==kTaskDone);
        ref.Delete();
    }
};
} // namespace cmdassistser
int main(int argc,char** argv) {
    return cmdassistser::Cases<cmdassistser::Native>(argc,argv,"cmdassistser64.tmp");
}
