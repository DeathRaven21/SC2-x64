#include "rulestates_fixture.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/CategoryLua.h"
extern "C" {
#include <lauxlib.h>
}
namespace rulestates {
using namespace Moho;
struct TestBlueprint final : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Driver {
    RRuleGameRulesImpl rules;
    ScriptState children[8];
    LuaInitGroups groups;
    CategoryLuaBindings categories{groups};
    Driver() {
        for (auto& child:children) groups.core.Apply(child.Get());
        rules.mCategories.Add("ALL",0u);
        Run("__active_mods={{value=19}} __blueprints={}");
    }
    void Run(const std::string& code) {
        auto* L=rules.State();
        if (luaL_loadstring(L,code.c_str()) || lua_pcall(L,0,0,0) || lua_gettop(L)) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
    }
    void Attach(U index) {
        auto& child=children[index];
        rules.AttachState(child.Get());
        Require(!child.Run("assert(type(__blueprints)=='table' and next(__blueprints)==nil) "
                           "assert(__active_mods[1].value==19 and not EntityCategoryEmpty(categories.ALL)) "
                           "__active_mods[1].value=20","@attach"));
    }
    void Detach(U index) {
        auto& child=children[index];
        rules.DetachState(child.Get());
        Require(!child.Run("assert(__blueprints==nil and categories.ALL and __active_mods[1].value==20)","@detach"));
    }
    void Apply(U key,U serial) {
        TestBlueprint bp("id",&rules);
        bp.mBlueprintOrdinal=int(key);
        Run(Input(key,serial));
        auto* L=rules.State();
        lua_getglobal(L,"input");
        LuaObject table(L,-1);
        lua_pop(L,1);
        rules.ApplyBlueprint(bp,table);
    }
    void CheckLatest(U id,U serial) {
        auto* L=rules.State();
        lua_getglobal(L,"input");
        LuaObject original(L,-1),copy=original;
        lua_pop(L,1);
        original.Release();
        Require(copy.Push());
        lua_setglobal(L,"copy");
        Run("assert(copy==input) local t=__blueprints["+std::to_string(id)+"] "
            "assert(t==input and t.Description=='revision"+std::to_string(serial)+"')");
    }
    void Helpers() {
        using Entry=RRuleGameRulesImpl::AttachedState;
        auto a=rules.AttachedStates().front();
        Entry b{},c{};
        b=a;
        while (a.dirty.size()>4) a.dirty.erase(a.dirty.begin(),std::next(a.dirty.begin(),3));
        c=a;
        std::vector<Entry> scratch;
        scratch.reserve(8);
        for (auto p:{&b,&a,&b}) scratch.insert(scratch.end(),*p);
        scratch.insert(scratch.begin()+1,c);
        for (auto& entry:scratch) {
            std::printf("%zu:",entry.dirty.size());
            for (U id:entry.dirty) std::printf("%u,",id);
        }
    }
    void Trace() {
        for (auto& entry:rules.AttachedStates()) {
            U index=0;
            while (index<8 && children[index].Get()!=entry.state) ++index;
            Require(index<8);
            std::printf("%u/%zu:",index,entry.dirty.size());
            for (U id:entry.dirty) std::printf("%u,",id);
        }
        std::putchar(' ');
    }
};
}
int main(int argc,char** argv) {
    Moho::BLUEPRINT_RegisterReflection();
    gpg::RTYPE_Register(&typeid(rulestates::TestBlueprint),gpg::RTYPE_Of<Moho::RBlueprint>(),".?AVRBlueprint@Moho@@");
    return rulestates::Run<rulestates::Driver>(argc>1 ? std::atoi(argv[1]) : 64);
}
