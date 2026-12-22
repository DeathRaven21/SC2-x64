#include "../src/moho/PathDebugger.h"
#include "../src/moho/ScriptState.h"
#include "pathdebugger_fixture.h"
extern "C" {
#include <lua.h>
}

namespace pathdebugger {
using namespace Moho;
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    LuaInitGroups groups;
    PathDebuggerLuaBindings bindings{groups};
    Native() {
        static bool first=true;
        if (first) {
            for (auto* f=groups.user.First();f;f=f->Next()) Describe(f->Name(),f->Category(),f->Help());
            first=false;
        }
        CScriptObject::Register(L);
        groups.user.Apply(L);
        Check(Top()<=1);
        lua_settop(L,0);
    }
    int Top() const { return lua_gettop(L); }
    U Count() const { return CScriptObject::InstanceCount(); }
    void Exec(const char* s) { Check(vm.Run(s,"@fixture")==0); }
    void WrongType() {
        struct Base final : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } base;
        lua_getglobal(L,"wrong");
        Check(base.Attach(LuaObject(L,-1)));
        lua_pop(L,1);
        Exec("badtype()");
        // Some native host implementations acquire a type descriptor only
        // after their first script calls. A lookup miss cannot be permanent.
        struct HostType final : gpg::RType {
            HostType() { gpg::RTYPE_Register(&typeid(Base),this); }
            const char* GetName() const override { return "TestUIHost"; }
            void Init() override {
                mSize=sizeof(Base);
                auto* type=gpg::RTYPE_Of<CScriptObject>();
                AddBase({type->GetName(),type,0});
                Finish();
            }
        };
        static HostType type;
        auto ref=gpg::REF_MakeDynamic(static_cast<CScriptObject*>(&base));
        Check(ref.mObj==&base && ref.mType==&type);
        Exec("badtype()");
    }
    void Probe() {
        lua_getglobal(L,"first");
        auto* p=CScriptObject::Find(L,-1);
        Check(p && dynamic_cast<CPathDebugger*>(p));
        auto ref=p->GetDerivedObjectRef();
        Check(ref.mObj==p && ref.mType==p->GetClass() && ref.mType->mSize==sizeof(CPathDebugger));
        std::printf("%s",p->GetClass()->GetName());
        lua_pop(L,1);
    }
};
} // namespace pathdebugger
int main(int argc,char** argv) {
    return pathdebugger::Run<pathdebugger::Native>(argc>1?std::atoi(argv[1]):256);
}
