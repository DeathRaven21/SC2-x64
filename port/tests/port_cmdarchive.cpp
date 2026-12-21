#include "../src/moho/CommandDispatchArchive.h"
#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandDispatchImpl.h"
#include "../src/moho/RWeakPtrType.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "cmdarchive_fixture.h"

namespace cmdarchive {
using namespace Moho;
using namespace gpg;
using Normal=IAiCommandDispatchImpl;
using Immediate=IAiCommandILDispatchImpl;

template<class T> static T* Make() {
    SerConstructResult result;
    RTYPE_Of<T>()->mSerLoadConstruct(nullptr,0,nullptr,&result);
    Check(result.mObj && result.mType==RTYPE_Of<T>() && result.mState==kTrackUnowned && result.mLoadFields);
    return static_cast<T*>(result.mObj);
}

struct Native {
    Sim sim;
    Unit unit{&sim};
    CUnitCommandQueue q{&unit};
    CUnitCommandIL immediate{&unit};
    CUnitCommand command;
    std::unique_ptr<Normal> normal;
    std::unique_ptr<Immediate> il;
    static void Init() {
        COMMAND_RegisterDispatchers();
        SER_RunHelpers();
        bptest::Describe<IAiCommandDispatch>();
        bptest::Describe<Normal>();
        bptest::Describe<IAiCommandILDispatch>();
        bptest::Describe<Immediate>();
        CUnitCommandQueue queue;
        { Normal d; queue.Subscribe(d); Check(d.Subscribed()); }
        Check(!queue.First());
        for (auto* type:{RTYPE_Of<Normal>(),RTYPE_Of<Immediate>()}) RRef{nullptr,type}.Delete();
    }
    static void Finish() {}
    static void CheckClean() {
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CommandTaskInstanceCount());
    }
    void Fill(U n) {
        normal.reset(Make<Normal>());
        il.reset(Make<Immediate>());
        for (auto* t:{static_cast<CCommandTask*>(normal.get()),static_cast<CCommandTask*>(il.get())}) {
            t->mUnit=&unit;
            t->mSim=&sim;
            t->mUnknown24=TaskValue(n);
            t->mResultOut=&normal->mResult;
            t->mResult=EAiResult(n%4);
        }
        normal->mIssued=n&1;
        normal->mIdle=n&2;
        normal->mQueue=n%5?&q:nullptr;
        il->mQueue=n%7?&immediate:nullptr;
        if (normal->mQueue) q.Subscribe(*normal);
        if (HasStage(n)) il->mStage=std::make_unique<CTaskStage>();
        if (!HasRoot(n)) return;
        auto* root=new CUnitGetBuiltTask;
        root->mUnit=&unit;
        root->mSim=&sim;
        root->mResultOut=&il->mResult;
        root->mResult=EAiResult(n%4);
        if (il->mStage) {
            auto* thread=il->mStage->NewThread(root,false);
            thread->mPending=int(n+91);
            if (Waiting(n)) thread->StartWaiting();
            if (Child(n)) new CUnitGetBuiltTask(static_cast<CCommandTask&>(*root));
        }
        il->mTasks[root]=&command;
    }
    void Save(FILE* file,U n) {
        Fill(n);
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        w.PreRegisterOwned(REF_Make(&unit));
        w.PreRegisterOwned(REF_Make(&sim));
        w.PreRegisterOwned(REF_Make(&q));
        w.PreRegisterOwned(REF_Make(&immediate));
        w.PreRegisterOwned(REF_Make(&command));
        RRef owner{};
        for (bool instant:{false,true}) {
            auto ref=instant ? REF_MakeDynamic(il.get()):REF_MakeDynamic(normal.get());
            if (!Mode(n)) w.WritePointer(ref,kTrackOwned,&owner);
            else {
                w.PreRegisterOwned(ref);
                if (Mode(n)==1) w.Write(ref.mType,ref.mObj,&owner);
                else ref.mType->mSerSave(&w,ref.mObj,0,&owner);
            }
            if (instant) RWeakPtrType<CUnitCommandIL>::WriteTarget(&w,il->mQueue,&owner);
            else RWeakPtrType<CUnitCommandQueue>::WriteTarget(&w,normal->mQueue,&owner);
        }
        w.Write(RTYPE_Of<CUnitCommandQueue>(),&q,&owner);
    }
    void Load(FILE* file,U n) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        r.PreRegister(REF_Make(&unit));
        r.PreRegister(REF_Make(&sim));
        r.PreRegister(REF_Make(&q));
        r.PreRegister(REF_Make(&immediate));
        r.PreRegister(REF_Make(&command));
        RRef owner{};
        for (bool instant:{false,true}) {
            auto* type=instant?RTYPE_Of<Immediate>():RTYPE_Of<Normal>();
            void* obj=nullptr;
            if (!Mode(n)) {
                auto* p=r.ReadPointer(&owner);
                Check(p->mObj && p->mType==type && p->mState==kTrackUnowned);
                obj=p->mObj;
                p->mState=kTrackOwned;
            } else {
                obj=instant ? static_cast<void*>(Make<Immediate>()):static_cast<void*>(Make<Normal>());
                r.PreRegister({obj,type});
                if (Mode(n)==1) r.Read(type,obj,&owner);
                else type->mSerLoad(&r,obj,0,&owner);
            }
            if (instant) {
                il.reset(static_cast<Immediate*>(obj));
                Check(RWeakPtrType<CUnitCommandIL>::ReadTarget(&r,&owner)==il->mQueue);
            } else {
                normal.reset(static_cast<Normal*>(obj));
                Check(RWeakPtrType<CUnitCommandQueue>::ReadTarget(&r,&owner)==normal->mQueue);
            }
            auto* t=instant ? static_cast<CCommandTask*>(il.get()):static_cast<CCommandTask*>(normal.get());
            Check(t->mUnit==&unit && t->mSim==&sim && t->mUnknown24==TaskValue(n));
            Check(t->mResultOut==&normal->mResult && t->mResult==EAiResult(n%4));
        }
        Check(normal->mIssued==bool(n&1) && normal->mIdle==bool(n&2));
        Check(normal->mQueue==(n%5?&q:nullptr) && il->mQueue==(n%7?&immediate:nullptr));
        Check(!q.First());
        r.Read(RTYPE_Of<CUnitCommandQueue>(),&q,&owner);
        Check(q.First()==(n%5?normal.get():nullptr));
        Check(bool(il->mStage)==HasStage(n) && il->mTasks.size()==U(HasRoot(n)));
        if (!HasRoot(n)) return;
        auto [root,cmd]=*il->mTasks.begin();
        Check(dynamic_cast<CUnitGetBuiltTask*>(root) && cmd==&command);
        Check(root->mResultOut==&il->mResult);
        auto* thread=root->mThread;
        Check(bool(thread)==HasStage(n));
        if (il->mStage) {
            Check(thread->mStage==il->mStage.get() && thread->mPending==int(n+91));
            Check((Waiting(n)?il->mStage->mWaiting:il->mStage->mRunning).mNext==thread);
            auto* top=dynamic_cast<CUnitGetBuiltTask*>(thread->mTaskTop);
            Check(top && (top!=root)==Child(n));
            if (Child(n)) Check(top->mResultOut==&root->mResult && top->mNext==root);
        }
    }
};
} // namespace cmdarchive

int main(int argc,char** argv) {
    return cmdarchive::Cases<cmdarchive::Native>(argc>1?std::atoi(argv[1]):256,"cmdarchive64.tmp");
}
