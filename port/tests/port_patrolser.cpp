#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandPatrol.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "patrolser_fixture.h"
#include "gpg/Archive.h"

namespace patrolser {
using namespace Moho;
using namespace gpg;
using Patrol=CUnitPatrolTask;
using Command=Broadcaster<ECommandEvent>;
using Nav=Broadcaster<EAiNavigatorEvent>;
static RType* type;

struct Native {
    Sim sim;
    Unit unit{&sim};
    Entity member;
    CUnitCommand cmd;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    static void Init() {
        COMMAND_RegisterPatrolTask();
        SER_RunHelpers();
        type=bptest::Describe<Patrol>();
        Check(type->mSerLoadConstruct && type->mFuncs[2]);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[2])(nullptr);
    }
    static void Finish() { Check(!CommandTaskInstanceCount() && !TaskInstanceCount()); }
    struct Record {
        RRef ref{};
        Command command;
        Nav nav;
        Record() {
            SerConstructResult result;
            type->mSerLoadConstruct(nullptr,0,nullptr,&result);
            Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && result.mLoadFields);
            auto* p=static_cast<Patrol*>(result.mObj);
            ref=REF_MakeDynamic(p);
            Check(ref.mObj==p && ref.mType==type);
            Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<EAiNavigatorEvent>>()).mObj==
                  static_cast<Listener<EAiNavigatorEvent>*>(p));
            Check(REF_UpcastStatic(ref,RTYPE_Of<Listener<ECommandEvent>>()).mObj==
                  static_cast<Listener<ECommandEvent>*>(p));
        }
        ~Record() { ref.Delete();Check(!command.First() && !nav.First()); }
    };
    void Save(FILE* file,U n) {
        Record rec;
        auto& task=*static_cast<Patrol*>(rec.ref.mObj);
        Values data(n);
        task.mUnit=&unit;task.mSim=&sim;
        task.mUnknown24=int(n&3);task.mResultOut=&result;task.mResult=EAiResult(n%4);
        task.mParent=n&1?&parent:nullptr;task.mCommand=n&2?&cmd:nullptr;
        std::memcpy(&task.mGoal,data.goal,36);
        task.mDistanceSquared=Radius(n);
        task.mNavigating=n&4;task.mDone=n&8;task.mAggressive=n&16;
        std::memcpy(&task.mBox,data.box,60);
        task.mTicks=n*5912317;
        auto& members=task.mReclaimed.mMembers;
        members.resize(n%8,nullptr);
        for (U i=0;i<n%8;++i) members[i]=i%3==0?&member:i%3==1?&unit:nullptr;
        if (n&32) rec.command.Subscribe(task);
        if (n&64) rec.nav.Subscribe(task);
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto ref:{REF_Make(&unit),REF_Make(&sim),REF_Make(&cmd),REF_Make(&parent),
                       REF_Make(&result),REF_Make(&member),rec.ref}) w.PreRegisterOwned(ref);
        if (n%3) type->mSerSave(&w,&task,0,nullptr);
        else w.Write(type,&task,nullptr);
        w.Write(RTYPE_Of<Command>(),&rec.command,nullptr);
        w.Write(RTYPE_Of<Nav>(),&rec.nav,nullptr);
    }
    void Load(FILE* file,U n) {
        Record rec;
        auto& task=*static_cast<Patrol*>(rec.ref.mObj);
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto ref:{REF_Make(&unit),REF_Make(&sim),REF_Make(&cmd),REF_Make(&parent),
                       REF_Make(&result),REF_Make(&member),rec.ref}) r.PreRegister(ref);
        if (n%3) type->mSerLoad(&r,&task,0,nullptr);
        else r.Read(type,&task,nullptr);
        Check(task.mUnit==&unit && task.mSim==&sim && task.mResultOut==&result);
        Check(task.mUnknown24==int(n&3) && task.mResult==EAiResult(n%4));
        Check(task.mParent==(n&1?&parent:nullptr) && task.mCommand==(n&2?&cmd:nullptr));
        Values(n).CheckData(&task.mGoal,&task.mBox);
        Check(floats::Bits(task.mDistanceSquared)==(n%17?floats::Bits(Radius(n)):0x7fc12345u));
        Check(task.mNavigating==bool(n&4) && task.mDone==bool(n&8) && task.mAggressive==bool(n&16));
        auto& members=task.mReclaimed.mMembers;
        Check(task.mTicks==n*5912317 && members.size()==n%8);
        for (U i=0;i<n%8;++i) Check(members[i]==(i%3==0?&member:i%3==1?&unit:nullptr));
        r.Read(RTYPE_Of<Command>(),&rec.command,nullptr);
        r.Read(RTYPE_Of<Nav>(),&rec.nav,nullptr);
        Check(rec.command.First()==((n&32)?static_cast<Listener<ECommandEvent>*>(&task):nullptr));
        Check(rec.nav.First()==((n&64)?static_cast<Listener<EAiNavigatorEvent>*>(&task):nullptr));
    }
};
} // namespace patrolser
int main(int argc,char** argv) {
    return cmdmoveser::Cases<patrolser::Native>(argc,argv,"patrolser64.tmp");
}
