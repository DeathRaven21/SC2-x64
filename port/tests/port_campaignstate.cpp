#include "campaignstate_fixture.h"
#include "CampaignState.h"
#include "CommandLine.h"
#include "Console.h"
#include "ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace campaignstate {
using namespace Moho;
struct Native {
    ScriptState vm;
    std::unique_ptr<CampaignState> state;
    Native() {
        const auto* flag=Console::Get().Find(Name);
        Check(flag!=nullptr);
        std::printf("%s [%s]\n",flag->Name(),flag->Help());
        Check(!vm.Run(info,"@campaign"));
    }
    void Begin(const char** args,U argc) {
        state=std::make_unique<CampaignState>(CommandLine(int(argc),args));
        Check(!state->menu && !state->selection && !state->index && !state->operationsPerFaction);
        Check(state->completed.empty() && state->sounds.empty() && !state->initialized && !state->skipNIS);
        std::printf("%d %d",int(state->unlock),state->difficulty);
        for (auto* text:{"ui_CampaignUnlock true","ui_CampaignUnlock 0"}) {
            Console::Get().Execute(text);
            std::printf(" %d",int(state->unlock));
        }
    }
    void Init(Trial t) {
        state->faction=t.Faction();
        for (const auto& name:t.Completed()) state->completed.insert(name);
        t.Sounds([&](auto* key,auto* value) { state->sounds.emplace(key,value); });
        lua_getglobal(vm.Get(),"info");
        state->info=LuaObject(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        state->difficulty=int(t.i%6);
        std::printf(" %d",state->LastOperation());
    }
    void Next() { std::printf(" %d",state->Next()); }
    void Prev() { std::printf(" %d",state->Previous()); }
    void ForceIndex(int i) { state->index=i; }
    void Cycle() { std::printf(" d%d",state->CycleDifficulty()); }
    const char* Sound(const char* name) const { return state->Sound(name); }
    void Field(const char* key,bool controller) {
        auto value=state->Field(key,controller);
        Check(value.Push());
        const char* name=lua_tostring(vm.Get(),-1);
        std::printf(" [%s]",name?name:"<nil>");
        lua_pop(vm.Get(),1);
    }
    void Preload() {
        state->QueueMovie([](auto&){});
        Check(state->PreloadMovie(Movie));
        std::printf(" %d",int(state->Preloading()));
    }
    void Finish() {
        state.reset();
        Check(!lua_gettop(vm.Get()));
    }
};
} // namespace campaignstate

int main(int argc,char** argv) { return campaignstate::Run<campaignstate::Native>(argc,argv); }
