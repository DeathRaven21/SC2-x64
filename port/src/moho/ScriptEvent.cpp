#include "ScriptEvent.h"
#include "InstanceCounter.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
using namespace gpg;
namespace {
InstanceCounter events{"class Moho::CScriptEvent"};
InstanceCounter waits{"class Moho::CWaitForTask"};

CScriptEvent* AsEvent(CScriptObject* object) {                                 // 0x4ffe50
    if (!object) return nullptr;
    auto ref=REF_UpcastStatic(REF_MakeDynamic(object),RTYPE_Of<CScriptEvent>());
    return static_cast<CScriptEvent*>(ref.mObj);
}

RRef* NewEvent(RRef* out) {                                                    // 0x4ff520
    *out=REF_MakeDynamic(new CScriptEvent);
    return out;
}
RRef* ConstructEvent(RRef* out,void* place) {                                   // 0x4ff5c0
    *out=REF_MakeDynamic(place ? new(place) CScriptEvent : nullptr);
    return out;
}
void DeleteEvent(void* p) { delete static_cast<CScriptEvent*>(p); }
void DestroyEvent(void* p) { static_cast<CScriptEvent*>(p)->~CScriptEvent(); }

struct CScriptEventTypeInfo final : RType {
    CScriptEventTypeInfo() {
        RTYPE_Register(&typeid(CScriptEvent),this,".?AVCScriptEvent@Moho@@");
    }
    const char* GetName() const override { return "CScriptEvent"; }
    void Init() override {                                                       // 0x4fe2a0
        mSize=sizeof(CScriptEvent);
        mFuncs[0]=reinterpret_cast<void*>(NewEvent);
        mFuncs[2]=reinterpret_cast<void*>(DeleteEvent);
        mFuncs[3]=reinterpret_cast<void*>(ConstructEvent);
        mFuncs[5]=reinterpret_cast<void*>(DestroyEvent);
        CScriptEvent sample;
        auto base=reinterpret_cast<std::uintptr_t>(static_cast<CScriptObject*>(&sample));
        auto offset=base-reinterpret_cast<std::uintptr_t>(&sample);
        auto* object=RTYPE_Of<CScriptObject>();
        AddBase({object->GetName(),object,int(offset)});                          // 0x4ff710
        auto* event=RTYPE_Of<CTaskEvent>();
        AddBase({event->GetName(),event,0});                                     // 0x4ff770
        Finish();
    }
};

void LoadEvent(ReadArchive* archive,void* p,int,RRef*) {                         // 0x4ff7d0
    auto* event=static_cast<CScriptEvent*>(p);
    RRef owner{};
    archive->Read(RTYPE_Of<CTaskEvent>(),static_cast<CTaskEvent*>(event),&owner);
    owner={};
    archive->Read(RTYPE_Of<CScriptObject>(),static_cast<CScriptObject*>(event),&owner);
}
void SaveEvent(WriteArchive* archive,void* p,int,RRef*) {                        // 0x4ff850
    auto* event=static_cast<CScriptEvent*>(p);
    RRef owner{};
    archive->Write(RTYPE_Of<CTaskEvent>(),static_cast<CTaskEvent*>(event),&owner);
    owner={};
    archive->Write(RTYPE_Of<CScriptObject>(),static_cast<CScriptObject*>(event),&owner);
}

struct CWaitForTaskTypeInfo final : RType {
    CWaitForTaskTypeInfo() {
        RTYPE_Register(&typeid(CWaitForTask),this,".?AVCWaitForTask@Moho@@");
    }
    const char* GetName() const override { return "CWaitForTask"; }
    void Init() override {                                                       // 0x4fe4c0
        mSize=sizeof(CWaitForTask);
        auto* task=RTYPE_Of<CTask>();
        AddBase({task->GetName(),task,0});                                       // 0x4ff8e0
        Finish();
    }
};

void ConstructWait(ReadArchive*,int,RRef*,SerConstructResult* result) {         // 0x4fe8d0
    result->SetUnowned(REF_MakeDynamic(new CWaitForTask),0);
}
void DeleteWait(void* p) { delete static_cast<CWaitForTask*>(p); }

void LoadWait(ReadArchive* archive,void* p,int,RRef*) {                          // 0x500410
    auto* task=static_cast<CWaitForTask*>(p);
    RRef owner{};
    archive->Read(RTYPE_Of<CTask>(),static_cast<CTask*>(task),&owner);
    owner={};
    archive->Read(RTYPE_Of<WeakPtr<STaskEventLinkage>>(),&task->mLink,&owner);
    owner={};
    archive->Read(RTYPE_Of<LuaObject>(),&task->mEvent,&owner);
}
void SaveWait(WriteArchive* archive,void* p,int,RRef*) {                         // 0x5004c0
    auto* task=static_cast<CWaitForTask*>(p);
    RRef owner{};
    archive->Write(RTYPE_Of<CTask>(),static_cast<CTask*>(task),&owner);
    owner={};
    archive->Write(RTYPE_Of<WeakPtr<STaskEventLinkage>>(),&task->mLink,&owner);
    owner={};
    archive->Write(RTYPE_Of<LuaObject>(),&task->mEvent,&owner);
}
} // namespace

void CScriptEvent::RegisterReflection() {
    TASK_RegisterReflection();
    CScriptObject::RegisterReflection();
    static CScriptEventTypeInfo eventType;
    static SerSaveLoadHelper<CScriptEvent> eventSerializer(LoadEvent,SaveEvent);
    static CWaitForTaskTypeInfo waitType;
    static SerConstructHelper<CWaitForTask> waitConstructor(ConstructWait,DeleteWait);
    static SerSaveLoadHelper<CWaitForTask> waitSerializer(LoadWait,SaveWait);
    SER_RunHelpers();
}

int CScriptEvent::InstanceCount() { return events.Update(0); }
CScriptEvent::CScriptEvent() { events.Update(1); }
CScriptEvent::~CScriptEvent() { events.Update(-1); }
RType* CScriptEvent::GetClass() const { return RTYPE_Of<CScriptEvent>(); }
RRef CScriptEvent::GetDerivedObjectRef() { return {this,GetClass()}; }

CScriptEvent* CScriptEvent::Find(const LuaObject& value) {
    if (!value.Push()) return nullptr;
    auto* state=value.State();
    auto* object=CScriptObject::Find(state,-1);
    lua_pop(state,1);
    return AsEvent(object);
}

CScriptEvent* CScriptEvent::Require(lua_State* state,int index) {
    bool hasHolder=false;
    auto* object=CScriptObject::Find(state,index,&hasHolder);
    if (!hasHolder) luaL_error(state,"Expected a game object. (Did you call with '.' instead of ':'?)");
    if (!object) luaL_error(state,"Game object has been destroyed");
    auto* event=AsEvent(object);
    if (!event) luaL_error(state,"Incorrect type of game object.  (Did you call with '.' instead of ':'?)");
    return event;
}

int CWaitForTask::InstanceCount() { return waits.Update(0); }
CWaitForTask::CWaitForTask() : CTask(nullptr) { waits.Update(1); }
CWaitForTask::CWaitForTask(const LuaObject& event) : CTask(nullptr),mEvent(event) { waits.Update(1); }

CWaitForTask::~CWaitForTask() {
    delete mLink.Get();
    mEvent.Release();
    mLink.UnlinkFromChain();
    waits.Update(-1);
}

int CWaitForTask::Execute() {
    auto* event=CScriptEvent::Find(mEvent);
    if (!event) return kTaskDone;
    mLink.Set(event->Wait(mThread));
    return mLink.Get() ? kTaskAgain : kTaskDone;
}
} // namespace Moho
