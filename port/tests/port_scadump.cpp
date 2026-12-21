#include "aniresource_native.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimConsole.h"
#include "gpg/Log.h"
#include "scadump_fixture.h"

namespace scadump {
using namespace Moho;
struct Observer : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Line(category,text);
    }
};
struct Native {
    Sim sim;
    Observer observer;
    ResourceManager& manager=ResourceManager::Get();
    CScaResourceFactory factory{&manager,Copy};
    CSimConCommand* command=nullptr;
    Native() {
        SCA_RegisterReflection();
        gpg::SER_RunHelpers();
        DISK_SetFileSystem(std::make_unique<Files>());
        manager.Initialize();
        SIM_RegisterVariables();
        command=CSimConCommand::Find("dumpSCAinfo");
        Check(command && !command->mUnrestricted && !command->AsVariable());
        gpg::GetLogBuffer()->AddTarget(&observer);
    }
    ~Native() {
        gpg::GetLogBuffer()->RemoveTarget(&observer);
        manager.Shutdown();
        DISK_SetFileSystem(nullptr);
    }
    void Direct(U count) {
        ConsoleArgs args;
        if (count) args.emplace_back("DumpSCAInfo");
        command->Execute(sim,args,{});
    }
    void Run(const char* text,bool enabled) {
        sim.mConsole.mCheatsEnabled=enabled;
        SIM_ExecuteCommand(sim,text);
    }
    void Trace() {
        for (auto& s:sim.mConsole.mMessages) std::printf("M[%s]",s.c_str());
        sim.mConsole.mMessages.clear();
    }
};
} // namespace scadump

int main(int argc,char** argv) {
    return scadump::Cases<scadump::Native>(argc,argv);
}
