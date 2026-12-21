#include "ai_brain_lua.h"
#include "neural_native.h"
#include "netdata_fixture.h"
#include "../src/moho/ArmyDebugCommands.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/Disk.h"
#include "gpg/Log.h"
#include <sstream>
#include <windows.h>

namespace neural {
struct MemoryFiles final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override {
        Check(!info);
        return neural::Resolve(name);
    }
};
struct Sink final : std::ostringstream {
    ~Sink() override { std::fputs(str().c_str(),stdout);Finish(); }
};
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct DataHost : aibrain64::Host {
    CRandomStream rng{1234};
    aibrain64::Vm game{*this};
    explicit DataHost(bool describe=true) {
        DISK_SetFileSystem(std::make_unique<MemoryFiles>());
        if (describe) game.Describe("LoadNetData","DumpNetData",true);
        game.Initialize(init);
        sim.mLua=game.L;
        SIM_SetDebugLuaHost(game.L,this);
        SIM_RegisterArmyDebugCommands();
        sim.mRandom=&rng;
    }
    ~DataHost() { DISK_SetFileSystem({}); }
    std::unique_ptr<std::ostream> OpenNeuralOutput(const std::string& path) override {
        if (Begin(path.c_str())) return std::make_unique<Sink>();
        return {};
    }
    std::string Script(const std::string& text) {
        aibrain64::Run(game.vm,text);
        return aibrain64::Result(game.vm);
    }
    void CheckState() {
        auto* command=CSimConCommand::Find("DumpNetData");
        Check(command && !command->mUnrestricted);
        auto previous=std::move(sim.mArmies);
        sim.mArmies.assign(step%3,&game.army);
        command->Execute(sim,{"DumpNetData"},{});
        sim.mArmies=std::move(previous);
        Check(!lua_gettop(game.L));
        Print(rng.mTwister.mIndex);
        auto& map=game.self.mSkirmish->mNetworks;
        Print(U(map.size()));
        for (auto& [name,net]:map) {
            std::printf("[%s]",name.c_str());
            DumpNetwork(*net);
        }
        std::puts("");
    }
};
} // namespace neural

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    neural::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    int status=neural::DataCases<neural::DataHost>(argc,argv);
    // Malformed data must leave a usable Lua stack. This input is
    // native-only because x86 accesses missing table elements unchecked.
    neural::DataHost host(false);
    auto error=host.Script(R"lua(
        function import()
            return {Bad={NumInputNodes=1,NumHiddenNodes=1,NumOutputNodes=1,
                         InputWeights={},InputBiasWeights={},HiddenWeights={},HiddenBiasWeights={}}}
        end
        local ok,message=pcall(brain.LoadNetData,brain)
        result=ok and "unexpected" or message
    )lua");
    neural::Check(error.find("missing neural network weight")!=std::string::npos);
    return status;
}
