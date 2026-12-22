#include "../src/moho/CommandUnits.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/SimDebugCommands.h"
#include "../src/moho/ThreadDispatch.h"
#include "simdiagnostic_fixture.h"
#include "gpg/Log.h"

namespace simdiagnostic {
using namespace Moho;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native : gpg::LogTarget {
    Sim sim;
    Native() {
        SIM_RegisterVariables();
        gpg::GetLogBuffer()->AddTarget(this);
        gpg::LogContext context("simulation");
        gpg::LOG_Write(1,"diagnostic");
    }
    void OnMessage(int level,const std::string& text,const std::vector<std::string>&,int) override {
        std::printf("<%d:%s>",level,text.c_str());
    }
    void CheckCommand(U i) {
        auto* command=CSimConCommand::Find(names[i]);
        Check(command && !command->mUnrestricted && !command->AsVariable());
    }
    void Run(const char* command,bool cheats,Point p,const char* player,const char* name,U index,U count) {
        CommandUnits selection;
        selection.mMembers.resize(count,nullptr);
        Army army;
        army.mConstant.mIndex=index;
        army.mConstant.mArmyName=name;
        if (player) army.mConstant.mPlayerName=player;
        gpg::Vector3 cursor{p.x,p.y,p.z};
        sim.mConsole.mCheatsEnabled=cheats;
        if (!cheats) CSimConCommand::Find("SimCrash")->Execute(sim,{},{});
        SIM_ExecuteCommand(sim,command,{&cursor,player ? &army:nullptr,&selection});
    }
    void Trace() {
        for (auto& s:sim.mConsole.mMessages)
            Message(s.c_str(),U(reinterpret_cast<std::uintptr_t>(&sim)));
        sim.mConsole.mMessages.clear();
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
    }
};
void CheckHost() {
    bool requested=false;
    SIM_SetDiagnosticHandler([&](LogDiagnostic event,const ConsoleArgs& args) {
        Check(event==LogDiagnostic::Crash && args==ConsoleArgs({"SimCrash","test"}));
        requested=true;
    });
    Sim sim;
    SIM_ExecuteCommand(sim,"SimCrash test");
    Check(!requested);
    sim.mConsole.mCheatsEnabled=true;
    SIM_ExecuteCommand(sim,"SimCrash test");
    Check(requested);
    SIM_SetDiagnosticHandler({});
}
} // namespace simdiagnostic
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    auto result=simdiagnostic::Cases<simdiagnostic::Native>(argc>1?std::atoi(argv[1]):512);
    simdiagnostic::CheckHost();
    return result;
}
