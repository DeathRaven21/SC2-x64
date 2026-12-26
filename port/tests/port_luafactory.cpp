#include "../src/moho/LuaFactory.h"
#include "../src/moho/CollisionBeamLua.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/ScriptState.h"
#include <cstdio>
#include <cstdlib>
extern "C" {
#include <lua.h>
}
#include "luafactory_script.inc"

namespace factorytest {
struct Value { unsigned value; };
static gpg::RRef* Place(gpg::RRef* out,void* dst) {
    *out=gpg::REF_Make(new(dst) Value{Construct()});
    return out;
}
static void Release(void* dst) { Destruct(&static_cast<Value*>(dst)->value); }
struct Type final : gpg::RType {
    Type() { gpg::RTYPE_Register(&typeid(Value),this); }
    const char* GetName() const override { return "factory_test"; }
    void Init() override {
        mSize=sizeof(Value);
        mFuncs[3]=reinterpret_cast<void*>(Place);
        mFuncs[5]=reinterpret_cast<void*>(Release);
        Finish();
    }
};

static void Test(unsigned n) {
    using namespace Moho;
    auto& beam=CollisionBeamMethods();
    auto& projectile=ProjectileMethods();
    auto& prop=PropMethods();
    auto& platoon=PlatoonMethods();                                           // 0x84a480
    static LuaMetatableFactory generic;
    LuaMetatableFactory* factories[]{&beam,&projectile,&prop,&platoon,&generic};
    ScriptState vm;
    auto* state=vm.Get();
    int index=1;
    for (auto* f:factories) {
        Check(f->Index()==index++);
        f->Get(state);
    }
    Check(lua_gettop(state)==1 && lua_isnil(state,1));
    Check(!vm.Run(verify,"@verify"));
    // The fixture deliberately registered these in slots 1..5. A PC
    // archive expects 30, 31, 32 and 37. Its tables must still be the
    // same objects as the ones already attached to live userdata.
    {
        lua_getglobal(state,"__factory_objects");
        LuaObject live(state,-1);
        lua_pop(state,1);
        auto saved=LuaFactory::SaveCache(live);
        Check(lua_gettop(state)==1 && saved.Push());
        lua_setglobal(state,"saved");
        Check(!vm.Run("local live=__factory_objects "
                      "assert(saved~=live and saved[30]==live[1] and saved[31]==live[2]) "
                      "assert(saved[32]==live[3] and saved[37]==live[4] and saved[5]==nil) "
                      "saved=nil","@save-factories"));
    }
    for (unsigned i=0;i<Count(n);++i) {
        const auto& factory=*factories[(n+i)%5];
        auto table=factory.Get(state);
        auto storage=LuaPushDefault(state,gpg::RTYPE_Of<Value>());
        Check(*storage.type==gpg::RTYPE_Of<Value>() && storage.object==storage.type+1);
        Check(static_cast<Value*>(storage.object)->value==made*7919u && lua_gettop(state)==2);
        Check(table.Push() && lua_setmetatable(state,-2));
        lua_pop(state,1);
    }
    Check(!vm.Run(again,"@again") && lua_gettop(state)==1);
    // Rejected constructors must leave the caller's stack unchanged.
    auto* type=gpg::RTYPE_Of<Value>();
    auto old=type->mFuncs[3];
    type->mFuncs[3]=nullptr;
    try { LuaPushDefault(state,type); std::abort(); }
    catch (const LuaRuntimeError& e) {
        Check(std::string(e.what())=="type factory_test is not default constructible");
    }
    auto reject=+[](gpg::RRef*,void*) -> gpg::RRef* { throw 5; };
    type->mFuncs[3]=reinterpret_cast<void*>(reject);
    try { LuaPushDefault(state,type); std::abort(); }
    catch (int code) { Check(code==5); }
    type->mFuncs[3]=old;
    Check(lua_gettop(state)==1 && lua_isnil(state,1));
}
} // namespace factorytest
int main(int argc,char** argv) {
    using namespace factorytest;
    static Type type;
    int n=argc>1 ? std::atoi(argv[1]) : 256;
    for (int i=0;i<n;++i) { Test(i); Emit(i); }
}
