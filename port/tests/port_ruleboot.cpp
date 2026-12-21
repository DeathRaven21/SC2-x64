#include "ruleboot_fixture.h"
#include "../src/moho/BackgroundTask.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/RuleScript.h"
#include "gpg/LuaChunk.h"
extern "C" {
#include <lua.h>
}

namespace ruleboot {
using namespace Moho;
static unsigned loads,evictions,trial;
static CDiskWatchHost host;
static SBackgroundTaskState work{"fixture",{},nullptr};
static CBackgroundTaskControl control{&work};

static void RunScript(lua_State* state,const std::string& code) {
    int top=lua_gettop(state);
    if (gpg::LoadLuaChunk(state,code,"@fixture") || lua_pcall(state,0,0,0) || lua_gettop(state)!=top) {
        std::fprintf(stderr,"rule runtime: %s\n",lua_tostring(state,-1));
        std::abort();
    }
}
static bool Load(lua_State* state,const char* path) {
    Require(!host.Empty() && RuleLoadScope::Rules()->State()==state);
    Require(RuleLoadScope::Control()==(trial%2 ? &control : nullptr));
    Require(std::string(path)=="/lua/RuleInit.lua");
    RunScript(state,"__blueprints={}");
    RunScript(state,Script(trial));
    ++loads;
    if (trial%7==6) throw std::runtime_error("partial rule init");
    return trial%4!=0;
}
static void Evict(const char* path) {
    Require(!RuleLoadScope::Rules() && !RuleLoadScope::Control());
    Require(std::string(path)=="/gamedata/bp.scd");
    ++evictions;
}
struct Entry final : RBlueprint {
    using RBlueprint::RBlueprint;
    gpg::RType* GetClass() const override { return nullptr; }
    gpg::RRef GetDerivedObjectRef() override { return {this,nullptr}; }
    ~Entry() override { std::printf(" %d",mBlueprintOrdinal); }
};
struct Driver {
    std::unique_ptr<RRuleGameRulesImpl> rules;
    explicit Driver(unsigned i) {
        trial=i;
        rules=RRuleGameRulesImpl::Create(Mods(i),i%2 ? &control : nullptr,{&host,nullptr,Load,Evict});
        Require(!host.Empty() && loads==i+1 && evictions==loads && RRuleGameRules::InstanceCount()==1);
    }
    ~Driver() {
        rules.reset();
        std::putchar('\n');
        Require(host.Empty() && !RRuleGameRules::InstanceCount());
    }
    void Exec(const std::string& code) { RunScript(rules->State(),code); }
    void Add(const char* key,int id) { rules->mCategories.Add(key,unsigned(id)); }
    void Publish() {
        for (const char* name:{"FIRST","SECOND","missing"}) {
            EntityCategory cat=rules->LookupCategory(name);
            auto first=cat.begin(),last=cat.end();
            Require(first.mHelper.mRules==rules.get() && last.mHelper.mRules==rules.get());
            Require(first.mOrdinal.mSet==&cat.mSet && last.mOrdinal.mSet==&cat.mSet);
            std::printf("%u %u ",first.mOrdinal.mPos,last.mOrdinal.mPos);
        }
        rules->FinishCategories();
    }
    void Event(const char* path) {
        host.Notify({path,1,997});
        std::printf("%d ",rules->HasEvents());
    }
    void Report() {
        auto* L=rules->State();
        lua_getglobal(L,"result");
        std::printf("%u %u %zu %s\n",loads,evictions,rules->mFootprints.mFootprints.size(),lua_tostring(L,-1));
        lua_pop(L,1);
        for (unsigned i=0;i<loads%17;++i) {
            auto entry=std::make_unique<Entry>("dummy",rules.get());
            auto& items=rules->mBlueprints;
            if (i%3==0) items.push_back(std::move(entry));
            else items.insert(items.begin()+(i%3==1 ? i/2 : i),std::move(entry));
        }
    }
};
}
int main(int argc,char** argv) {
    return ruleboot::Run<ruleboot::Driver>(argc>1 ? std::atoi(argv[1]) : 128);
}
