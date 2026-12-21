#include "rulescript_fixture.h"
#include "../src/moho/BackgroundTask.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/RuleScript.h"
#include "gpg/Log.h"
#include "gpg/LuaChunk.h"
#include <optional>
extern "C" {
#include <lua.h>
}
namespace rulescript {
using namespace Moho;
struct Driver : gpg::LogTarget {
    RRuleGameRulesImpl rules;
    SBackgroundTaskState state{"fixture",{},nullptr};
    CBackgroundTaskControl control{&state};
    std::optional<RuleLoadScope> scope;
    Driver() {
        gpg::GetLogBuffer()->AddTarget(this);
        for (const auto& item:RuleUtilityBindings) std::printf("%s:%s\n",item.name,item.help);
    }
    void OnMessage(int kind,const std::string& msg,const std::vector<std::string>&,int) override {
        std::printf("%d %s\n",kind,msg.c_str());
    }
    void Begin(bool use) {
        state.mProgress=1;
        state.mStatus=BackgroundStatus::Running;
        scope.emplace(rules,use ? &control : nullptr);
        Require(RuleLoadScope::Rules()==&rules);
        RegisterLuaBindings(rules.State(),RuleUtilityBindings,2,nullptr);
    }
    void End() {
        std::printf("progress %d\n",int(state.mProgress));
        scope.reset();
        Require(!RuleLoadScope::Rules() && !RuleLoadScope::Control());
    }
    void Run(const std::string& code) {
        auto* L=rules.State();
        if (gpg::LoadLuaChunk(L,code,"@fixture") || lua_pcall(L,0,0,0) || lua_gettop(L)) {
            std::fprintf(stderr,"rules: %s\n",lua_tostring(L,-1));
            std::abort();
        }
    }
    void Defaults() {
        auto* L=rules.State();
        lua_pushliteral(L,"marker");
        auto opts=GetDefaultPlayerOptions(L);
        Require(lua_gettop(L)==1 && opts.Push());
        lua_setglobal(L,"opts");
        lua_pop(L,1);
    }
    void Collect() { rules.Collect(); }
    void Reset() { rules.ResetScriptState(); }
};
}
int main(int argc,char** argv) {
    return rulescript::Run<rulescript::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
