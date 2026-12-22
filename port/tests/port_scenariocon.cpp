#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimDebugCommands.h"
#include "../src/moho/ThreadDispatch.h"
#include "ai_brain_lua.h"
#include "scenariocon_fixture.h"

namespace scenariocon {
using namespace Moho;
struct Native {
    ScriptState vm;
    Sim sim;
    Native() {
        SIM_RegisterVariables();
        sim.mLua=vm.Get();
        auto* method=CSimConCommand::Find("ScenarioMethod");
        auto* crash=CSimConCommand::Find("sim_DebugCrash");
        Check(method && method->mUnrestricted && !method->AsVariable());
        Check(crash && !crash->mUnrestricted && !crash->AsVariable());
        aibrain64::Run(vm,init);
    }
    void Run(const char* command,bool cheats,U sender) {
        sim.mConsole.mSender=sender;
        sim.mConsole.mCheatsEnabled=cheats;
        if (!cheats) CSimConCommand::Find("sim_DebugCrash")->Execute(sim,{},{});
        SIM_ExecuteCommand(sim,command);
        std::printf("%s %d ",aibrain64::Result(vm).c_str(),lua_gettop(vm.Get()));
        for (auto source:sim.mConsole.mRequesters) std::printf("%u,",source);
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
        std::puts("");
        aibrain64::Run(vm,"result=''");
    }
};
static void CheckHost() {
    // The offline x86 loader has no C++ exception dispatcher. Check
    // callback failures separately in the native host.
    struct Observer final : LuaCallObserver {
        U errors=0;
        void OnError(const char* name,const char*) noexcept override {
            Check(std::string(name)=="Fail");
            ++errors;
        }
    } observer;
    Native host;
    auto& sim=host.sim;
    SIM_ExecuteCommand(sim,"ScenarioMethod Fail; ScenarioMethod Act");
    Check(observer.errors==1 && aibrain64::Result(host.vm)=="ea0" && !lua_gettop(host.vm.Get()));
    U count=0;
    SIM_SetDiagnosticHandler([&](LogDiagnostic event,const ConsoleArgs& args) {
        Check(event==LogDiagnostic::Crash && args==ConsoleArgs({"sim_DebugCrash","fixture"}));
        ++count;
    });
    SIM_ExecuteCommand(sim,"sim_DebugCrash fixture");
    Check(!count);
    sim.mConsole.mCheatsEnabled=true;
    SIM_ExecuteCommand(sim,"sim_DebugCrash fixture");
    Check(count==1);
    SIM_SetDiagnosticHandler({});
}
} // namespace scenariocon

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    int status=scenariocon::Cases<scenariocon::Native>(argc,argv);
    scenariocon::CheckHost();
    return status;
}
