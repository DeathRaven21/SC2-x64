#include "rulewatch_fixture.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/RuleScript.h"
#include "gpg/Log.h"
extern "C" {
#include <lauxlib.h>
}

namespace rulewatch {
using namespace Moho;
struct Blueprint final : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Driver : gpg::LogTarget {
    RRuleGameRulesImpl rules;
    ScriptState targets[2];
    Driver() {
        auto* L=rules.State();
        Require(!luaL_dostring(L,init));
        for (auto& state:targets) rules.AttachState(state.Get());
        Blueprint bp("id",&rules);
        bp.mBlueprintOrdinal=42;
        lua_newtable(L);
        LuaObject input(L,-1);
        lua_pop(L,1);
        rules.ApplyBlueprint(bp,input);
        gpg::GetLogBuffer()->AddTarget(this);
    }
    ~Driver() {
        for (auto& state:targets) rules.DetachState(state.Get());
    }
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
    void Event(const char* path,U action) { rules.Notify({path,action,0}); }
    void Step(U which) {
        rules.UpdateState(targets[which].Get(),{[] { return time*double(0.001f); },Map});
        Require(!RuleLoadScope::Rules() && !RuleLoadScope::Control());
        const auto& entries=rules.AttachedStates();
        std::printf("%u %zu %zu ",time,entries[0].dirty.size(),entries[1].dirty.size());
        for (const auto& item:rules.PendingReloads()) Pending(item.deadline,item.path.c_str(),item.count);
        std::putchar('\n');
    }
    void Finish() {
        auto* L=rules.State();
        lua_getglobal(L,"log");
        std::puts(lua_tostring(L,-1));
        lua_pop(L,1);
        Require(rules.PendingReloads().empty());
    }
};
}
int main(int argc,char** argv) {
    Moho::BLUEPRINT_RegisterReflection();
    gpg::RTYPE_Register(&typeid(rulewatch::Blueprint),gpg::RTYPE_Of<Moho::RBlueprint>(),".?AVRBlueprint@Moho@@");
    return rulewatch::Run<rulewatch::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
