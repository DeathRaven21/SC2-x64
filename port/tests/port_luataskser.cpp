#include "../src/moho/LuaTask.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/KoreReflection.h"
#include "luataskser_fixture.h"
extern "C" {
#include <lua.h>
}

namespace luataskser {
using namespace Moho;
using namespace gpg;
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    CTaskStage stage;
    CScriptEvent event;

    Native() {
        CLuaTask::Register(L,stage);
        Run(init);
        lua_getglobal(L,"event");
        Check(event.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        Run(bind);
    }
    void Run(const std::string& code) {
        if (!state.Run(code,"@fixture") && !lua_gettop(L)) return;
        auto* msg=lua_tostring(L,-1);
        std::fprintf(stderr,"luataskser: %s\n",msg?msg:"top");
        std::abort();
    }
    void Tick() { stage.Tick(); }
    void Set() { event.Set(true); }
    static void Counts() {
        Check(!CLuaTask::InstanceCount() && !CWaitForTask::InstanceCount() && !CScriptEvent::InstanceCount());
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CScriptObject::InstanceCount());
    }
    void Empty() { Check(stage.mRunning.Empty() && stage.mWaiting.Empty()); }
    void CheckStack(unsigned mode) {
        auto& head=mode ? stage.mWaiting : stage.mRunning;
        Check(!head.Empty() && head.mNext->mNext==&head);
        CTask* top=static_cast<CTaskThread*>(head.mNext)->mTaskTop;
        if (mode==2) {
            auto* wait=dynamic_cast<CWaitForTask*>(top);
            Check(wait && wait->mLink.Get()==event.mLinkages.mNext);
            top=top->mNext;
        }
        auto* task=dynamic_cast<CLuaTask*>(top);
        Check(task && task->ArgumentCount()==(mode ? 0 : 2));
        Check(CLuaTask::Find(task->State())==task);
        lua_getglobal(L,"task");
        Check(lua_tothread(L,-1)==task->State());
        lua_pop(L,1);
    }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        a.PreRegisterOwned(REF_Make(&stage));
        a.Write(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        a.Write(event.GetClass(),&event,nullptr);
        lua_getglobal(L,"task");
        LuaObject alias(L,-1);
        lua_pop(L,1);
        a.Write(RTYPE_Of<LuaObject>(),&alias,nullptr);
        RRef owner{};
        auto* extra=lua_newthread(L);
        a.WritePointer(Kore::LuaStateRef(extra),kTrackOwned,&owner);
        lua_pop(L,1);
        Check(!lua_gettop(L) && !a.mResets);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        a.PreRegister(REF_Make(&stage));
        a.Read(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        a.Read(event.GetClass(),&event,nullptr);
        LuaObject alias;
        a.Read(RTYPE_Of<LuaObject>(),&alias,nullptr);
        Check(alias.Push());
        lua_setglobal(L,"task");
        RRef owner{};
        auto* extra=Kore::ReadLuaState(a,&owner,true);
        Check(extra && !CLuaTask::Find(extra) && !lua_gettop(L));
    }
};

static void Setup() {
    CLuaTask::RegisterReflection();
    auto* type=RTYPE_Of<CLuaTask>();
    Check(type->mSize==sizeof(CLuaTask) && type->mBases.size()==1);
    Check(type->mBases[0].mType==RTYPE_Of<CTask>());
    SerConstructResult made;
    type->mSerLoadConstruct(nullptr,0,nullptr,&made);
    Check(made.mState==kTrackUnowned && made.mLoadFields && made.mType==type);
    auto ref=REF_MakeDynamic(static_cast<CLuaTask*>(made.mObj));
    Check(ref.mObj==made.mObj && ref.mType==type);
    ref.Delete();
    Native::Counts();
}
} // namespace luataskser

int main(int argc,char** argv) {
    luataskser::Setup();
    return luataskser::Run<luataskser::Native>(argc>1 ? std::atoi(argv[1]) : 128,"luataskser64.tmp");
}
