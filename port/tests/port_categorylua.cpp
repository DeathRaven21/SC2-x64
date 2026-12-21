#include "categorylua_fixture.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace catlua {
using namespace Moho;
struct Blueprint : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { std::abort(); }
    gpg::RRef GetDerivedObjectRef() override { std::abort(); }
};
struct Rules : RRuleGameRules {
    char catalog;
    explicit Rules(char c) : catalog(c) {}
    mutable Blueprint temp{"mapped",this};
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    RBlueprint* AtOrdinal(int i) const override {
        temp.mBlueprintId=Id(catalog,i);
        return &temp;
    }
};
struct Native {
    Rules a{'A'},b{'B'};
    LuaInitGroups groups;
    CategoryLuaBindings bindings{groups};
    Native() {
        gpg::SER_RunHelpers();
        for (auto* f=groups.core.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
    }
    static void Put(lua_State* L,Rules& rules,const char* name,const std::vector<U>& ordinals) {
        EntityCategory c;
        c.mHelper.mRules=&rules;
        for (U i:ordinals) c.mSet.Add(i);
        auto result=MakeLuaCategory(L,c);
        c.mSet.Add(777);
        auto& copy=AsEntityCategory(result);
        Check(copy.mHelper.mRules==&rules && copy.mSet.Count()+1==c.mSet.Count());
        Check(result.Push());
        lua_setglobal(L,name);
    }
    std::string CheckPair(const std::vector<U>& x,const std::vector<U>& y) {
        ScriptState vm;
        auto* L=vm.Get();
        groups.core.Apply(L);
        Check(lua_gettop(L)==1 && lua_isnil(L,1));
        lua_pop(L,1);
        Put(L,a,"a",x);
        Put(L,b,"b",y);
        Check(!lua_gettop(L));
        Check(!vm.Run(R"lua(
            assert(not pcall(EntityCategoryEmpty,{}))
            assert(not pcall(EntityCategoryGetUnitList,nil))
            local fake=setmetatable({}, {__index={_c_object=a}})
            assert(not pcall(EntityCategoryEmpty,fake))
            local c=a+b
            moho.EntityCategory.__gc(c)
            assert(not pcall(EntityCategoryEmpty,c))
        )lua","@invalid"));
        if (vm.Run(script,"@categorylua")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        return lua_tostring(L,-1);
    }
};
} // namespace catlua

int main(int argc,char** argv) { return catlua::Run<catlua::Native>(argc,argv); }
