#include "../src/moho/PhysicsCommands.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Sim.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/ThreadDispatch.h"
#include "physcommands_fixture.h"

namespace physcommands {
using namespace Moho;
struct Native {
    Sim sim;
    ScriptState vm;
    Native() {
        LuaInitGroups groups;
        PhysicsLuaBindings defs(groups,sim);
        for (auto* entry=groups.sim.First();entry;entry=entry->Next())
            std::printf("[%s][%s][%s]",entry->Name(),entry->Category(),entry->Help());
        groups.sim.Apply(vm.Get());
        SIM_RegisterVariables();
        Sim invalid;
        invalid.mConsole.mCheatsEnabled=true;
        for (auto name:keys) {
            auto* command=CSimConCommand::Find(name);
            Check(command && !command->mUnrestricted);
            command->Execute(invalid,{name,"1","2"},{});
            auto& messages=invalid.mConsole.mMessages;
            Check(messages.size()==2 && messages.front()==std::string("usage: ")+name+" [new-value]");
            messages.clear();
        }
    }
    void Execute(const char* cmd,bool cheats) {
        sim.mConsole.mCheatsEnabled=cheats;
        SIM_ExecuteCommand(sim,cmd);
    }
    void Script(const char* text) { Check(!vm.Run(text,"@fixture")); }
    void Trace() {
        for (auto& text:sim.mConsole.mMessages) std::printf("[%s]",text.c_str());
        sim.mConsole.mMessages.clear();
        floats::Print(*sim.mPhysConstants);
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
    }
};
} // namespace physcommands
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return physcommands::Cases<physcommands::Native>(argc,argv);
}
