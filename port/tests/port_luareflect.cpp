#include "../src/moho/LuaReflect.h"
#include "ref_native.h"
#include "gpg/RPointerType.h"
#include "luareflect_fixture.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
namespace luareflect {
using namespace Moho;
struct Array : Type,gpg::RIndexed {
    const char* GetName() const override { return "Ints"; }
    const gpg::RIndexed* IsIndexed() const override { return this; }
    int GetCount(void* p) const override { return static_cast<Ints*>(p)->count; }
    void SetCount(void* p,unsigned n) const override { static_cast<Ints*>(p)->Resize(n); }
    Ref SubscriptIndex(void* p,int i) const override {
        auto& values=*static_cast<Ints*>(p);
        Check(i>=0 && i<values.count);
        return {values.data+i,types[2]};
    }
};

struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Native() {
        Run("input={123,456}");
        int value=5;
        auto* p=&value;
        Check(!Read(gpg::RPointerType<int>::MakeRef(&p),false) && value==123);
    }
    void Run(const std::string& source) {
        if (!vm.Run(source,"@fixture") && !lua_gettop(L)) return;
        std::fprintf(stderr,"Lua error %s\n",lua_tostring(L,-1));
        std::abort();
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string text=lua_tostring(L,-1);
        lua_pop(L,1);
        return text;
    }
    void Write(const Ref& ref,bool reuse) {
        LuaObject dst;
        if (reuse) {
            lua_getglobal(L,"output");
            dst=LuaObject(L,-1);
            lua_pop(L,1);
            REF_ToLua(ref,dst);
        } else dst=REF_ToLua(ref,L);
        Check(dst.Push());
        lua_setglobal(L,"output");
        Check(!lua_gettop(L));
    }
    bool Read(const Ref& ref,bool ignore) {
        lua_getglobal(L,"input");
        LuaObject value(L,-1);
        lua_pop(L,1);
        auto ok=REF_FromLua(value,ref,ignore);
        Check(!lua_gettop(L));
        return ok;
    }
};
} // namespace luareflect

int main(int argc,char** argv) {
    return luareflect::Run<luareflect::Native,luareflect::Array>(argc>1 ? std::atoi(argv[1]) : 128);
}
