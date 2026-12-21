#include "../src/moho/ScriptObject.h"
#include "../src/moho/LuaFactory.h"
#include "../src/moho/ScriptState.h"
#include "scriptobj_fixture.h"
#include <memory>
#include <cstring>
#include "../src/moho/LuaCallObserver.h"
extern "C" {
#include <lua.h>
}

namespace scriptobj {
using namespace Moho;
struct Object final : CScriptObject {
    using CScriptObject::CScriptObject;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};

struct Native {
    ScriptState vm;
    lua_State* state=vm.Get();
    std::vector<LuaObject> results;
    LuaObject args[5];
    std::unique_ptr<Object> self;
    WeakPtr<CScriptObject> weak;
    int Count() const { return CScriptObject::InstanceCount(); }
    int Top() const { return lua_gettop(state); }
    LuaObject Global(const char* name) {
        lua_getglobal(state,name);
        LuaObject out(state,-1);
        lua_pop(state,1);
        return out;
    }
    static int Drop(lua_State* s) {
        static_cast<Native*>(LuaBindingContext(s))->self.reset();
        return 0;
    }
    Native() {
        CScriptObject::Register(state);
        static const LuaBinding drop{"DropNative","",Drop};
        RegisterLuaBindings(state,&drop,1,this);
        Check(!vm.Run(setup,"@fixture"));
        for (U i=0;i<5;++i) args[i]=Global(keys[i]);
        Check(!Count() && !Top());
        std::vector<LuaObject> values(args,args+2);
        values.insert(values.begin()+1,args+2,args+4);
        values.push_back(args[4]);
        values.insert(values.begin()+1,args,args+1);
        values.insert(values.end()-1,args+1,args+3);
        Check(values.size()==8);
        for (auto& v:values) Print(v);
    }
    void Begin(U n,const char* kind) {
        auto prototype=Global(kind);
        if (n%7==2) {
            self=std::make_unique<Object>();
            Check(!self->Initialize({}));
            Check(!self->Initialize(Global("Throws")));
            Check(!self->Initialize(Global("Nothing")));
            Check(!self->Table().State());
            Check(self->Attach(Global("Instance")));
        } else {
            LuaObject missing;
            const auto& b=n%3==0 ? missing : args[1];
            if (n%2==0) self=std::make_unique<Object>(prototype,args[0],b,args[2]);
            else {
                self=std::make_unique<Object>();
                Check(self->Initialize(prototype,args[0],b,args[2]));
            }
        }
        weak.Set(self.get());
        Check(weak.Get()==self.get() && self->Describe().find("CScriptObject at ")==0);
        Check(self->Table().Push() && CScriptObject::Find(state,-1)==self.get());
        lua_setglobal(state,"current");
        Check(self->Holder().Push() && CScriptObject::Find(state,-1)==self.get());
        auto* ptr=lua_touserdata(state,-1);
        lua_pop(state,1);
        lua_pushlightuserdata(state,ptr);
        Check(CScriptObject::Find(state,-1)==self.get());
        lua_pop(state,1);
        lua_pushlightuserdata(state,this);
        Check(!CScriptObject::Find(state,-1));
        lua_pop(state,1);
    }
    void Status() {
        lua_getglobal(state,"Status");
        Check(!lua_pcall(state,0,1,0));
        std::printf("%s ",lua_tostring(state,-1));
        lua_pop(state,1);
    }
    void Print(const LuaObject& val) {
        Check(val.Push());
        std::printf("%s ",lua_isnil(state,-1) ? "-" : lua_tostring(state,-1));
        lua_pop(state,1);
    }
    void Get(const char* name) { Print(self->Get(name)); }
    void Execute(const char* name,U n,bool gap) {
        LuaObject a[5];
        for (U i=0;i<n;++i) if (!(gap && i==1)) a[i]=args[i];
        bool success=self->Call(name,results,a[0],a[1],a[2],a[3],a[4]);
        std::printf("%d/%u ",success,unsigned(results.size()));
        for (auto& value:results) Print(value);
    }
    void End(U) {
        self.reset();
        Check(!weak.Get() && !weak.mNext && !weak.mOwner);
    }
};

static void CheckObservers(lua_State* state) {
    struct Observer : LuaCallObserver {
        unsigned calls=0;
        void OnError(const char* method,const char* text) noexcept override {
            Check(!std::strcmp(method,"fail"));
            Check(!std::strcmp(text,calls ? "(non-string error)" : "sentinel"));
            ++calls;
        }
    } outer;
    auto fail=[&](bool table) {
        lua_pushcfunction(state,[](lua_State* L){return lua_error(L);});
        if (table) lua_newtable(state);
        else lua_pushliteral(state,"sentinel");
        Check(LuaCallback(state,1,0,"fail")==LUA_ERRRUN);
        Check(lua_gettop(state)==1 && lua_type(state,-1)==(table ? LUA_TTABLE:LUA_TSTRING));
        lua_pop(state,1);
    };
    fail(false);
    {
        Observer inner;
        fail(false);
        Check(inner.calls==1 && outer.calls==1);
    }
    fail(true);
    Check(outer.calls==2 && !lua_gettop(state));
}

static void NativeChecks() {
    ScriptState vm;
    auto* state=vm.Get();
    CheckObservers(state);
    struct Bad : gpg::RType { const char* GetName() const override { return "test"; } } bad;
    bad.mSize=sizeof(int);
    int value=9;
    try { LuaPushCopy(state,{&value,&bad}); std::abort(); }
    catch (const LuaRuntimeError&) {}
    auto reject=+[](gpg::RRef*,void*,gpg::RRef*) -> gpg::RRef* { throw 7; };
    bad.mFuncs[4]=reinterpret_cast<void*>(reject);
    try { LuaPushCopy(state,{&value,&bad}); std::abort(); }
    catch (int code) { Check(code==7); }
    Check(!lua_gettop(state));
}
} // namespace scriptobj

int main(int argc,char** argv) {
    scriptobj::NativeChecks();
    return scriptobj::Run<scriptobj::Native>(argc>1 ? std::atoi(argv[1]) : 256);
}
