#include "ResearchTaskArchive.h"
#include "ResearchArchive.h"
#include "ResearchTask.h"
#include "RWeakPtrType.h"
#include "SimArmyReflect.h"
#include "SimReflect.h"

namespace Moho {
namespace {
using namespace gpg;
using Queue=CResearchQueue;
using QueueChannel=Broadcaster<EResearchQueueStatus>;
using Dispatch=IResearchDispatchImpl;
using Script=CResearchScriptTask;

template<class T> void Field(ReadArchive& a,T& value) {
    RRef owner{};
    a.Read(RTYPE_Of<T>(),&value,&owner);
}
template<class T> void Field(WriteArchive& a,T& value) {
    RRef owner{};
    a.Write(RTYPE_Of<T>(),&value,&owner);
}

void QueueArgs(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) { // 0x8c0510
    RRef owner{};
    WriteSimArmy(*a,static_cast<Queue*>(p)->mArmy,&owner);
    out->mState=kTrackUnowned;
}
void ConstructQueue(ReadArchive* a,int,RRef*,SerConstructResult* out) {       // 0x8c0700
    RRef owner{};
    SimArmy* army;
    ReadSimArmy(*a,army,&owner);
    out->SetUnowned(REF_Make(new Queue(army)),0);
}
template<class A> void TransferQueue(A* a,void* p,int,RRef*) {               // 0x8c1540, 0x8c1600
    auto& q=*static_cast<Queue*>(p);
    Field(*a,static_cast<QueueChannel&>(q));
    Field(*a,q.mCommands);
    Field(*a,q.mType);
    if constexpr (std::is_same_v<A,ReadArchive>) {
        a->ReadUInt(&q.mUnknown20);
        q.mDirty=true;
    } else a->WriteUInt(q.mUnknown20);
}

// The child may point at its parent's result. Register each result address
// before following the rest of the stack, including the CTask link below it.
void LoadTask(ReadArchive* a,void* p,int,RRef*) {                            // 0x8c3c30
    auto& t=*static_cast<CResearchTask*>(p);
    a->PreRegister(REF_Make(&t.mResult));
    Field(*a,static_cast<CTask&>(t));
    RRef owner{};
    ReadSimArmy(*a,t.mArmy,&owner);
    ReadSim(*a,t.mSim,&owner);
    a->ReadInt(&t.mState);
    Field(*a,t.mResult);
    t.mResultOut=RWeakPtrType<EResearchResult>::ReadTarget(a,&owner);          // 0x8c4190
}
void SaveTask(WriteArchive* a,void* p,int,RRef*) {                          // 0x8c3d30
    auto& t=*static_cast<CResearchTask*>(p);
    a->PreRegisterOwned(REF_Make(&t.mResult));
    Field(*a,static_cast<CTask&>(t));
    RRef owner{};
    WriteSimArmy(*a,t.mArmy,&owner);
    WriteSim(*a,t.mSim,&owner);
    a->WriteInt(t.mState);
    Field(*a,t.mResult);
    a->WritePointer(REF_Make(t.mResultOut),kTrackUnowned,&owner);
}

void ConstructDispatch(ReadArchive*,int,RRef*,SerConstructResult* out) {    // 0x8bf100
    out->SetUnowned(REF_MakeDynamic(new Dispatch),0);
}
void LoadDispatch(ReadArchive* a,void* p,int version,RRef*) {               // 0x8bf920
    auto& d=*static_cast<Dispatch*>(p);
    Field(*a,static_cast<CResearchTask&>(d));
    a->ReadBool(&d.mPopNext);
    RRef owner{};
    d.mQueue=RWeakPtrType<Queue>::ReadTarget(a,&owner);
    // Later saves restore the listener from the queue and the thread from
    // the stage. A version-zero dispatch must install both itself.
    if (version<1) d.Start();
}
void SaveDispatch(WriteArchive* a,void* p,int,RRef*) {                       // 0x8bf9e0
    auto& d=*static_cast<Dispatch*>(p);
    Field(*a,static_cast<CResearchTask&>(d));
    a->WriteBool(d.mPopNext);
    RRef owner{};
    RWeakPtrType<Queue>::WriteTarget(a,d.mQueue,&owner);
}

void LoadScript(ReadArchive* a,void* p,int,RRef*) {                         // 0x8c3460
    auto& task=*static_cast<Script*>(p);
    Field(*a,static_cast<CResearchTask&>(task));
    Field(*a,static_cast<CScriptObject&>(task));
    RRef owner{};
    task.mCommand=RWeakPtrType<CResearchCommand>::ReadTarget(a,&owner);
    a->ReadString(&task.mName);
    Field(*a,task.mData);
    unsigned ticks{};
    a->ReadUInt(&ticks);
    task.mDuration=int(ticks);
    a->ReadUInt(&task.mTech);
    task.mDefinition=nullptr;                                                // resolved by Definition()
}
void SaveScript(WriteArchive* a,void* p,int,RRef*) {                         // 0x8c3570
    auto& task=*static_cast<Script*>(p);
    Field(*a,static_cast<CResearchTask&>(task));
    Field(*a,static_cast<CScriptObject&>(task));
    RRef owner{};
    RWeakPtrType<CResearchCommand>::WriteTarget(a,task.mCommand,&owner);
    a->WriteString(task.mName);
    Field(*a,task.mData);
    a->WriteUInt(unsigned(task.mDuration));
    a->WriteUInt(task.mTech);
}
} // namespace

void RESEARCH_RegisterTaskArchive() {
    RESEARCH_RegisterArchive();
    RESEARCH_RegisterTasks();
    static SerSaveConstructHelper<Queue> args(QueueArgs);
    static SerConstructHelper<Queue> queue(ConstructQueue,[](void* p){ delete static_cast<Queue*>(p); });
    static SerSaveLoadHelper<Queue> queueFields(TransferQueue<ReadArchive>,TransferQueue<WriteArchive>);
    static SerSaveLoadHelper<CResearchTask> taskFields(LoadTask,SaveTask);
    static SerConstructHelper<Dispatch> dispatch(ConstructDispatch,[](void* p){ delete static_cast<Dispatch*>(p); });
    static SerSaveLoadHelper<Dispatch> dispatchFields(LoadDispatch,SaveDispatch);
    static SerSaveLoadHelper<Script> scriptFields(LoadScript,SaveScript);
}
} // namespace Moho
