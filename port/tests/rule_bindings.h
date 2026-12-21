#pragma once
#include "blueprint_vm.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/RuleBindings.h"
#include "gpg/LuaChunk.h"

namespace bindtest {
using namespace Moho;
using bptest::Check;
template<std::size_t N> void Metadata(const LuaBinding (&entries)[N]) {
    for (const auto& entry:entries)
        std::printf("%s/%s\n",entry.name,entry.Help());
}

struct Session {
    static inline std::string source;
    static void Run(lua_State* state,const std::string& code) {
        int top=lua_gettop(state);
        if (gpg::LoadLuaChunk(state,code,"@fixture") || lua_pcall(state,0,0,0) || lua_gettop(state)!=top) {
            std::fprintf(stderr,"rule runtime: %s\n",lua_tostring(state,-1));
            std::abort();
        }
    }
    static bool Load(lua_State* state,const char*) {
        Run(state,"__blueprints={}");
        Run(state,source);
        return true;
    }
    CDiskWatchHost host;
    std::unique_ptr<RRuleGameRulesImpl> rules;
    explicit Session(const std::string& script,bool spew=false) {
        source=script;
        rules=RRuleGameRulesImpl::Create({},nullptr,{&host,nullptr,Load,[](const char*){},spew});
    }
    // Use the normal VFS and script loader instead of the synthetic source.
    Session(std::nullptr_t,const std::string& mods)
        :rules(RRuleGameRulesImpl::Create(mods,nullptr,{&host})) {}
    void Exec(const std::string& code) {
        RuleLoadScope active(*rules,nullptr);
        Run(rules->State(),code);
    }
    std::string Snapshot(gpg::RObject* value) const {
        auto L=rules->State();
        auto table=REF_ToLua(value->GetDerivedObjectRef(),L);
        Check(table.Push());
        auto result=bpdata::Export(L,-1);
        lua_pop(L,1);
        return result;
    }
    std::string Global(const char* name) const {
        auto L=rules->State();
        lua_getglobal(L,name);
        auto result=bpdata::Export(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace bindtest
