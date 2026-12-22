#include "WldRulePreload.h"
#include "RuleScript.h"
#include "rulepreload_fixture.h"
#include <atomic>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace rulepreload {
using namespace Moho;
static std::atomic<U> loads,evictions;

static bool Load(lua_State* L,const char* path) {
    Require(!std::strcmp(path,"/lua/RuleInit.lua") && !RuleLoadScope::Control());
    Require(RuleLoadScope::Rules() && RuleLoadScope::Rules()->State()==L);
    ++loads;
    return true;
}
static void Evict(const char* path) {
    Require(!std::strcmp(path,"/gamedata/bp.scd") && !RuleLoadScope::Rules());
    ++evictions;
}
void TestWorkerFailure() {
    CDiskWatchHost watch;
    {
        WldRulePreload cache({&watch,nullptr,[](lua_State*,const char*)->bool {
            throw std::logic_error("fixture");
        },Evict});
        cache.Queue();
        cache.Resume();
        for (auto name:{"","12345"}) {
            try { cache.Resolve(name); Require(false); }
            catch (const std::logic_error& e) { Require(!std::strcmp(e.what(),"fixture")); }
            Require(!cache.Resolve(name));
        }
    }
    Require(watch.Empty());
}
struct Native {
    CDiskWatchHost watch;
    ScriptState vm;
    LuaInitGroups groups;
    RuleStartup startup{&watch,nullptr,Load,Evict};
    WldRulePreload cache{startup};
    WldRulePreloadBindings forms{groups,cache};
    Native() {
        loads=evictions=0;
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(vm.Get());
    }
    void Queue() { cache.Queue(); }
    void Unload(bool modded) { cache.Unload(modded); }
    U Loads() { Require(loads==evictions && !watch.Empty()); return loads; }
    void Resume(bool direct) {
        if (direct) cache.Resume();
        else Require(!vm.Run("assert(select('#',ResumeBackgroundLoadingThread())==0)","@fixture"));
        Require(cache.Resumed());
    }
    U Resolve(const std::string& mods) {
        auto& owner=cache.Resolve(mods);
        if (!owner) return 0;
        auto* L=owner->State();
        lua_getglobal(L,"__active_mods");
        int type=lua_type(L,-1);
        lua_pop(L,1);
        Require(type==LUA_TTABLE || type==LUA_TNIL);
        return type==LUA_TTABLE ? 1:2;
    }
    void FinalQueue(int i) {
        cache.Unload(false); cache.Unload(true);
        Require(!Resolve("") && !Resolve("12345") && watch.Empty());
        if (i&1) cache.Queue();
        else { WldRulePreload pending(startup); pending.Queue(); }
    }
};
} // namespace rulepreload
int main(int argc,char** argv) {
    rulepreload::TestWorkerFailure();
    return rulepreload::Run<rulepreload::Native>(argc,argv);
}
