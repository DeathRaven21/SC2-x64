#include "KoreReflection.h"
#include "KoreArchiveInternal.h"
#include "KoreLuaInternal.h"
extern "C" {
#include <lstate.h>
}

namespace Moho::Kore {
using namespace gpg;
namespace {
struct StackGuard {
    lua_State* L;
    int top;
    explicit StackGuard(lua_State* state) : L(state),top(lua_gettop(L)) {}
    ~StackGuard() { lua_settop(L,top); }
};
} // namespace

struct LuaArchive::Impl {
    // A serializer may recursively open another archive on the same VM.
    // Separate the pointer namespaces and restore the outer session on exit.
    static thread_local Impl* active;
    Impl* previous=nullptr;
    const void* archive;
    detail::Bridge bridge;
    std::deque<LuaReference> wrappers;
    Impl(const void* a,lua_State* root) : archive(a),bridge(root) {
        if (!root || G(root)->mainthread!=root) throw LuaRuntimeError("expected root Lua state");
        previous=active;
        active=this;
    }
    ~Impl() {
        auto** link=&active;
        while (*link!=this) link=&(*link)->previous;
        *link=previous;
    }
    static Impl& Find(const void* a,lua_State* root) {
        for (auto* i=active;i;i=i->previous) {
            if (i->archive==a && (!root || i->bridge.L==root)) return *i;
        }
        throw LuaRuntimeError("Lua object has no active archive for this state");
    }
    static void SaveWrapper(WriteArchive*,void*,int,RRef*,SerSaveConstructResult* out) { // 0x4e3df0
        out->mState=kTrackUnowned;
    }
    static void LoadWrapper(ReadArchive* a,int,RRef*,SerConstructResult* out) {   // 0x4e3f00
        auto& session=Find(a,nullptr);
        auto* L=session.bridge.L;
        StackGuard guard(L);
        session.bridge.CheckSpace(0);
        auto* co=lua_newthread(L);
        session.wrappers.emplace_back(L,-1);
        out->SetUnowned(LuaStateRef(co),0);
    }
    static void SaveState(WriteArchive* a,void* p,int,RRef* owner) {              // 0x4e43b0
        auto* co=static_cast<lua_State*>(p);
        auto* L=G(co)->mainthread;
        auto& graph=Find(a,L).bridge;
        a->WritePointer(LuaStateRef(L),kTrackUnowned,owner);
        StackGuard guard(L);
        graph.CheckSpace(0);
        // Keep the child suspended. Pushing directly onto the root also
        // avoids altering its saved stack capacity at a growth boundary.
        setthvalue(L,L->top,co);
        ++L->top;
        auto value=graph.CaptureThread(lua_gettop(L),0);
        auto context=REF_Make(&graph.state);
        detail::WritePtr(*a,static_cast<State*>(value.pointer),&context);
    }
    static void LoadState(ReadArchive* a,void* p,int,RRef* owner) {                // 0x4e4360
        auto* co=static_cast<lua_State*>(p);
        auto* L=ReadLuaState(*a,owner);
        if (!L || L!=G(co)->mainthread) throw LuaRuntimeError("invalid Lua root");
        auto& graph=Find(a,L).bridge;
        auto context=REF_Make(&graph.state);
        auto* saved=detail::ReadPtr<State>(*a,&context);
        if (!saved) throw LuaRuntimeError("missing Lua thread");
        StackGuard guard(L);
        graph.CheckSpace(0);
        if (saved!=&graph.state && !graph.references.count(saved)) {
            graph.PushThread(saved,0,co);
            return;
        }
        // A LuaObject may already have materialized the coroutine. LuaPlus
        // can rebind a wrapper. Native handles are the thread pointers, so
        // redirect the archive entry to the previously materialized thread.
        graph.Push(Value::Reference(Value::Thread,saved),0);
        auto* existing=lua_tothread(L,-1);
        if (!existing) throw LuaRuntimeError("invalid Lua thread alias");
        if (existing==co) return;
        for (auto& entry:a->mPointers) {
            if (entry.mObj==co && entry.mType==RTYPE_Of<lua_State>()) {
                entry.mObj=existing;
                return;
            }
        }
        throw LuaRuntimeError("cannot rebind a standalone Lua state");
    }
    static void SaveObject(WriteArchive* a,void* p,int,RRef* owner) {             // 0x4e4290
        auto& object=*static_cast<LuaObject*>(p);
        auto* L=object.State();
        if (!L) {
            a->WritePointer(LuaStateRef(nullptr),kTrackUnowned,owner);
            return;
        }
        auto& graph=Find(a,L).bridge;
        a->WritePointer(LuaStateRef(L),kTrackUnowned,owner);
        StackGuard guard(L);
        if (!lua_checkstack(L,4) || !object.Push()) throw LuaRuntimeError("Lua object unavailable");
        auto value=graph.Capture(lua_gettop(L),0);
        auto context=REF_Make(&graph.state);
        WriteValue(*a,value,&context);
    }
    static void LoadObject(ReadArchive* a,void* p,int,RRef* owner) {               // 0x4e4200
        auto& object=*static_cast<LuaObject*>(p);
        auto* L=ReadLuaState(*a,owner);
        if (!L) {
            object.Release();
            return;
        }
        auto& graph=Find(a,L).bridge;
        StackGuard guard(L);
        auto context=REF_Make(&graph.state);
        auto value=ReadValue(*a,&context);
        graph.Push(value,0);
        object=LuaObject(L,-1);
    }
};
thread_local LuaArchive::Impl* LuaArchive::Impl::active=nullptr;

void RegisterReflection() {
    RegisterTypes();
    detail::Define<LuaObject>("LuaObject",".?AVLuaObject@LuaPlus@@");
    detail::Define<lua_State>("LuaState",".?AVLuaState@LuaPlus@@");
    detail::Fields<LuaObject>(LuaArchive::Impl::LoadObject,LuaArchive::Impl::SaveObject);
    static SerSaveConstructHelper<lua_State> writer(LuaArchive::Impl::SaveWrapper);
    // The Lua collector owns the native coroutine. Release its registry
    // reference with the archive session, including on a failed read.
    static SerConstructHelper<lua_State> reader(LuaArchive::Impl::LoadWrapper,[](void*){});
    detail::Fields<lua_State>(LuaArchive::Impl::LoadState,LuaArchive::Impl::SaveState);
    SER_RunHelpers();
}
RType* LuaStateType() {
    RegisterReflection();
    return RTYPE_Of<lua_State>();
}
RRef LuaStateRef(lua_State* L) { return {L,LuaStateType()}; }
lua_State* ReadLuaState(ReadArchive& a,RRef* owner,bool owned) {
    auto* ref=a.ReadPointer(owner);
    if (!ref->mObj) return nullptr;
    if (ref->mType!=LuaStateType()) throw LuaRuntimeError("expected LuaState");
    if (owned) ref->mState=kTrackOwned;
    return static_cast<lua_State*>(ref->mObj);
}

LuaArchive::LuaArchive(WriteArchive& a,lua_State* root) : mImpl(std::make_unique<Impl>(&a,root)) {
    a.PreRegisterOwned(LuaStateRef(root));
}
LuaArchive::LuaArchive(ReadArchive& a,lua_State* root) : mImpl(std::make_unique<Impl>(&a,root)) {
    a.PreRegister(LuaStateRef(root));
}
LuaArchive::~LuaArchive()=default;
} // namespace Moho::Kore
