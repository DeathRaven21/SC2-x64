#include "../src/moho/ScriptEvent.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/KoreReflection.h"
#include "scriptevent_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scriptevent {
using namespace Moho;
using namespace gpg;

struct Other final : CScriptObject {
    RType* GetClass() const override { return RTYPE_Of<CScriptObject>(); }
    RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};

static int Require(lua_State* state) {
    CScriptEvent::Require(state,1);
    return 0;
}
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    CTaskStage stage;
    CScriptEvent* event=nullptr;
    Native() {
        CScriptObject::Register(L);
        lua_pushcfunction(L,Require);
        lua_setglobal(L,"requireEvent");
        Run(init);
        auto ref=RTYPE_Of<CScriptEvent>()->NewRef();
        event=static_cast<CScriptEvent*>(ref.mObj);
        Check(event && ref.mType==event->GetClass());
        auto* base=static_cast<CScriptObject*>(event);
        auto dynamic=base->GetDerivedObjectRef();
        Check(dynamic.mObj==event && dynamic.mType==ref.mType);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>()).mObj==base);
        Check(REF_MakeDynamic(base).mObj==event);
        lua_getglobal(L,"current");
        Check(event->Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        Run(bind);
        Check(CScriptEvent::Find(event->Table())==event);
        Check(CScriptEvent::Find(event->Holder())==event);
        Run("requireEvent(current) requireEvent(current._c_object)");
        Other other;
        lua_getglobal(L,"other");
        Check(other.Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Run("rejects({},'Expected a game object.')");
        Run("rejects(other,'Incorrect type of game object.')");
    }
    void Run(const std::string& code) {
        if (!state.Run(code,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"scriptevent: %s\n",lua_tostring(L,-1));
        std::abort();
    }
    static void Counts() {
        Check(!CScriptEvent::InstanceCount() && !CWaitForTask::InstanceCount());
        Check(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CScriptObject::InstanceCount());
    }
    void Start(unsigned n,bool signaled) {
        event->Set(signaled);
        for (unsigned i=0;i<n;++i) {
            auto* task=new CWaitForTask(i%2 ? event->Table() : event->Holder());
            Check(stage.NewThread(task,true));
        }
    }
    void Verify(unsigned n,bool waiting,bool signaled) {
        Check(!lua_gettop(L) && event->mSet==signaled);
        auto& expected=waiting?stage.mWaiting:stage.mRunning;
        Check((waiting?stage.mRunning:stage.mWaiting).Empty());
        auto* link=event->mLinkages.mNext;
        unsigned seen=0;
        for (auto* node=expected.mNext;node!=&expected;node=node->mNext) {
            auto* th=static_cast<CTaskThread*>(node);
            auto* task=dynamic_cast<CWaitForTask*>(th->mTaskTop);
            Check(task && th->mWaiting==waiting && th->mStage==&stage);
            Check(task->mThread==th && task->mOwned && !task->mNext);
            Check(CScriptEvent::Find(task->mEvent)==event);
            if (waiting) {
                Check(link!=&event->mLinkages && task->mLink.Get()==link);
                Check(task->mLink.Get()->mThread.Get()==th);
                link=link->mNext;
            } else Check(!task->mLink.Get());
            Check(++seen<=n);
        }
        Check(link==&event->mLinkages && seen==n);
    }
    void Tick() { stage.Tick(); }
    void Set() { event->Set(true); }
    void Cancel() { stage.DestroyThreads(); Check(event->mLinkages.Empty()); }
    void Save(FILE* f) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        a.PreRegisterOwned(REF_Make(&stage));
        a.Write(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        a.Write(event->GetClass(),event,nullptr);
        Check(!a.mResets);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive session(a,L);
        a.PreRegister(REF_Make(&stage));
        a.Read(RTYPE_Of<CTaskStage>(),&stage,nullptr);
        a.Read(event->GetClass(),event,nullptr);
        Check(event->Table().Push());
        lua_setglobal(L,"current");
    }
    void End(bool viaBase) {
        LuaObject previous=event->Table();
        if (viaBase) delete static_cast<CScriptObject*>(event);
        else event->GetDerivedObjectRef().Delete();
        event=nullptr;
        Check(!CScriptEvent::Find(previous));
        CWaitForTask orphan(previous);
        Check(orphan.Execute()==kTaskDone);
        Run("assert(IsDestroyed(current))");
        Run("rejects(current,'Game object has been destroyed')");
    }
};

static void Setup() {
    CScriptEvent::RegisterReflection();
    RTYPE_Register(&typeid(Other),RTYPE_Of<CScriptObject>(),".?AVCScriptObject@Moho@@");
    auto* t=RTYPE_Of<CScriptEvent>();
    Check(t->mSize==sizeof(CScriptEvent) && t->mBases.size()==2);
    Check(t->mBases[0].mType==RTYPE_Of<CScriptObject>() && t->mBases[1].mType==RTYPE_Of<CTaskEvent>());
    auto construct=reinterpret_cast<RRef* (*)(RRef*,void*)>(t->mFuncs[3]);
    RRef ref;
    alignas(CScriptEvent) unsigned char place[sizeof(CScriptEvent)];
    construct(&ref,place);
    Check(ref.mObj==place && ref.mType==t);
    reinterpret_cast<void (*)(void*)>(t->mFuncs[5])(place);
    construct(&ref,nullptr);
    Check(!ref.mObj && ref.mType==t);
    auto* wait=RTYPE_Of<CWaitForTask>();
    SerConstructResult result;
    wait->mSerLoadConstruct(nullptr,0,nullptr,&result);
    Check(result.mState==kTrackUnowned && result.mLoadFields && result.mType==wait);
    Check(static_cast<CWaitForTask*>(result.mObj)->Execute()==kTaskDone);
    RRef{result.mObj,result.mType}.Delete();
    Native::Counts();
}
} // namespace scriptevent

int main(int argc,char** argv) {
    scriptevent::Setup();
    return scriptevent::Run<scriptevent::Native>(argc>1 ? std::atoi(argv[1]) : 256,"scriptevent64.tmp");
}
