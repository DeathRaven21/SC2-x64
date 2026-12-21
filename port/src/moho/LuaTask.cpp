#include "LuaTask.h"
#include "LuaCallObserver.h"
#include "InstanceCounter.h"
#include "KoreReflection.h"
extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lstate.h>
}

namespace Moho {
namespace {
InstanceCounter tasks{"class Moho::CLuaTask"};
char taskMap;

// LuaPlus stores the task pointer at wrapper +0x14. Keep the equivalent
// association private to each VM, with weak keys for the child states.
void PushMap(lua_State* L) {
    lua_pushlightuserdata(L,&taskMap);
    lua_rawget(L,LUA_REGISTRYINDEX);
    if (lua_istable(L,-1)) return;
    lua_pop(L,1);
    lua_newtable(L);
    lua_newtable(L);
    lua_pushliteral(L,"k");
    lua_setfield(L,-2,"__mode");
    lua_setmetatable(L,-2);
    lua_pushlightuserdata(L,&taskMap);
    lua_pushvalue(L,-2);
    lua_rawset(L,LUA_REGISTRYINDEX);
}

void SetTask(lua_State* L,CLuaTask* task) {
    PushMap(L);
    lua_pushthread(L);
    if (task) lua_pushlightuserdata(L,task);
    else lua_pushnil(L);
    lua_rawset(L,-3);
    lua_pop(L,1);
}

int Fork(lua_State* L) {                                                        // 0x4fddf0
    luaL_checktype(L,1,LUA_TFUNCTION);
    auto* stage=static_cast<CTaskStage*>(LuaBindingContext(L));
    if (!LuaIsMainThread(L)) {
        if (auto* task=CLuaTask::Find(L))
            if (task->mThread) stage=task->mThread->mStage;
    }
    if (!stage) return luaL_error(L,"ForkThread requires a task stage");
    const int count=lua_gettop(L);
    auto* child=lua_newthread(L);                                               // 0x500960
    if (!lua_checkstack(child,count+6)) return luaL_error(L,"too many thread arguments");
    {
        auto thread=std::make_unique<CTaskThread>(stage);
        auto* task=new CLuaTask(thread.get(),child);
        lua_pushvalue(L,1);
        lua_xmove(L,child,1);
        for (int i=2;i<=count;++i) task->AppendArgument(LuaObject(L,i));
        if (int mask=lua_gethookmask(L)) lua_sethook(child,lua_gethook(L),mask,0);
        thread.release();
    }
    return 1;
}

int Kill(lua_State* L) {                                                        // 0x4fe1c0
    auto* task=CLuaTask::Find(LuaArgument(L,1).Thread());
    if (task && task->mThread) {
        auto* thread=task->mThread;
        thread->StartWaiting();
        thread->RemoveAllTasks();
    }
    return 0;
}

int WaitFor(lua_State* L) {                                                     // 0x4fea70
    CScriptEvent::Require(L,1);
    auto* task=CLuaTask::Find(L);
    if (!task || !task->mThread) return luaL_error(L,"WaitFor requires a task thread");
    CTask::Attach(new CWaitForTask(LuaObject(L,1)),task->mThread,true);
    // LuaPlus discards the C arguments before leaving the yield results.
    lua_settop(L,0);
    lua_pushnumber(L,0);
    return lua_yield(L,1);
}

int Suspend(lua_State* L) {                                                     // 0x4fec90
    auto* task=CLuaTask::Find(L);
    if (!task || !task->mThread) return luaL_error(L,"SuspendCurrentThread requires a task thread");
    task->mThread->StartWaiting();
    lua_settop(L,0);
    lua_pushnumber(L,1);
    return lua_yield(L,1);
}

int Resume(lua_State* L) {                                                      // 0x4fed70
    auto* task=CLuaTask::Find(LuaArgument(L,1).Thread());
    if (task && task->mThread) task->Wake(0,false);
    return 0;
}

int Current(lua_State* L) {                                                     // 0x4fee50
    // The LuaPlus helper at 0xecbc90 actually creates a fresh thread on
    // the root state. It compares unequal even to a second CurrentThread.
    auto* root=G(L)->mainthread;
    lua_newthread(root);
    if (root!=L) lua_xmove(root,L,1);
    return 1;
}
} // namespace

bool LuaIsMainThread(lua_State* state) { return state && G(state)->mainthread==state; }

const LuaBinding CLuaTask::Bindings[6]{
    {"ForkThread","thread = ForkThread(function, ...)\nSpawns a new thread running the given function with the given args.",Fork},
    {"KillThread","KillThread(thread) -- destroy a thread started with ForkThread()",Kill},
    {"WaitFor","WaitFor(event) -- suspend this thread until the event is set",WaitFor},
    {"SuspendCurrentThread","SuspendCurrentThread() -- suspend this thread indefinitely. Some external event must eventually call ResumeThread() to resume it.",Suspend},
    {"ResumeThread","ResumeThread(thread) -- resume a thread that had been suspended with SuspendCurrentThread(). Does nothing if the thread wasn't suspended.",Resume},
    {"CurrentThread","thread=CurrentThread() -- get a handle to the running thread for later use with ResumeThread() or KillThread()",Current}
};

namespace {
struct CLuaTaskTypeInfo final : gpg::RType {
    CLuaTaskTypeInfo() { gpg::RTYPE_Register(&typeid(CLuaTask),this,".?AVCLuaTask@Moho@@"); }
    const char* GetName() const override { return "CLuaTask"; }
    void Init() override {                                                       // 0x4fdad0
        mSize=sizeof(CLuaTask);
        auto* type=gpg::RTYPE_Of<CTask>();
        AddBase({type->GetName(),type,0});                                      // 0x4ff630
        Finish();
    }
};
} // namespace

struct CLuaTaskSerializer {
    static void Construct(gpg::ReadArchive*,int,gpg::RRef*,gpg::SerConstructResult* result) {
        result->SetUnowned(gpg::REF_MakeDynamic(new CLuaTask),0);               // 0x4fdc50
    }
    static void Delete(void* p) { delete static_cast<CLuaTask*>(p); }           // 0x4ff690

    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {              // 0x5002f0
        auto& task=*static_cast<CLuaTask*>(p);
        gpg::RRef owner{};
        a->Read(gpg::RTYPE_Of<CTask>(),static_cast<CTask*>(&task),&owner);
        owner={};
        auto* child=Kore::ReadLuaState(*a,&owner,true);                          // 0x5005c0
        a->ReadInt(&task.mArguments);
        task.Bind(child);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {             // 0x500370
        auto& task=*static_cast<CLuaTask*>(p);
        gpg::RRef owner{};
        a->Write(gpg::RTYPE_Of<CTask>(),static_cast<CTask*>(&task),&owner);
        owner={};
        a->WritePointer(Kore::LuaStateRef(task.mState),gpg::kTrackOwned,&owner);
        a->WriteInt(task.mArguments);
        SetTask(task.mState,&task);
    }
};

void CLuaTask::RegisterReflection() {
    CScriptEvent::RegisterReflection();
    static CLuaTaskTypeInfo type;
    static gpg::SerConstructHelper<CLuaTask> construct(CLuaTaskSerializer::Construct,CLuaTaskSerializer::Delete);
    static gpg::SerSaveLoadHelper<CLuaTask> fields(CLuaTaskSerializer::Load,CLuaTaskSerializer::Save);
    gpg::SER_RunHelpers();
}

void CLuaTask::Register(lua_State* state,CTaskStage& stage) {
    RegisterReflection();
    CScriptObject::Register(state);
    PushMap(state);
    lua_pop(state,1);
    RegisterLuaBindings(state,Bindings,6,&stage);
}

CLuaTask* CLuaTask::Find(lua_State* state) {
    if (!state || !lua_checkstack(state,4)) return nullptr;
    PushMap(state);
    lua_pushthread(state);
    lua_rawget(state,-2);
    auto* task=static_cast<CLuaTask*>(lua_touserdata(state,-1));
    lua_pop(state,2);
    return task;
}

int CLuaTask::InstanceCount() { return tasks.Update(0); }

CLuaTask::CLuaTask() : CTask(nullptr) { tasks.Update(1); }

CLuaTask::CLuaTask(CTaskThread* thread,lua_State* child) : CTask(thread) {
    Bind(child);
    tasks.Update(1);
}

void CLuaTask::Bind(lua_State* child) {
    if (!child || LuaIsMainThread(child) || !lua_checkstack(child,4))
        throw LuaRuntimeError("expected a Lua coroutine");
    if (auto* owner=Find(child);owner && owner!=this)
        throw LuaRuntimeError("Lua coroutine already belongs to a task");
    if (mState!=child) {
        lua_pushthread(child);
        LuaObject handle(child,-1);
        lua_pop(child,1);
        if (mState) SetTask(mState,nullptr);
        mHandle=handle;
        mState=child;
    }
    SetTask(child,this);
}

CLuaTask::~CLuaTask() {
    if (mState) SetTask(mState,nullptr);
    if (mRemoved) *mRemoved=true;
    mHandle.Release();
    tasks.Update(-1);
}

void CLuaTask::AppendArgument(const LuaObject& value) {
    if (!value.PushArgument(mState).IsPresent()) throw LuaRuntimeError("invalid Lua task argument");
    ++mArguments;
}

int CLuaTask::Execute() {
    auto* child=mState;
    if (!child) return kTaskDone;
    bool yielded=lua_status(child)==LUA_YIELD;
    // A completed coroutine may have returned a number. LuaPlus uses that
    // delay once but would then retry the number as a function.
    if (!yielded && (mArguments<0 || mArguments>=lua_gettop(child) || !lua_isfunction(child,1)))
        return kTaskDone;
    LuaObject keepAlive(mHandle);
    bool removed=false;
    mRemoved=&removed;
    int result;
    try {
        // LuaPlus feeds the entire yield result back as the resume values.
        result=lua_resume(child,yielded ? lua_gettop(child) : mArguments);
    } catch (...) {                                                              // 0x4fd9a2
        if (!removed) mRemoved=nullptr;
        return 1;
    }
    if (removed) return 1;
    mRemoved=nullptr;
    if (result && result!=LUA_YIELD) {
        LuaCallObserver::Report(child,"lua_resume");
        return kTaskDone;
    }
    mArguments=0;
    LuaArgument delay(child,1);
    if (!delay.IsNumber()) return kTaskDone;
    int ticks=delay.ToInteger();
    return ticks>=0 ? ticks : kTaskDone;
}
} // namespace Moho
