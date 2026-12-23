#include "GameApplicationEntry.h"
#include "CommandLine.h"
#include "IWinApp.h"
#include "ResourceManager.h"
#include "gameapplicationentry_fixture.h"
#include <stdexcept>

namespace appentry {
using namespace Moho;
struct Launcher final : IWinApp {
    Launcher(const CommandLine& command,ResourceManager& resources)
        :IWinApp(command,resources,{},nullptr,"SupCom","SupremeCommander") { Text("construct"); }
    ~Launcher() override { Text("destroy"); }
    bool Initialize() override { return true; }
    void Frame() override {}
    void Shutdown() override {}
};
static ResourceHooks Manual() { ResourceHooks hooks; hooks.manual=true;return hooks; }
struct Native {
    ResourceManager resources{nullptr,Manual()};
    GameApplicationEntry entry;
    bool names=true,installed=false;
    Native() {
        entry.ticks=Ticks;
        entry.elapsed=[](std::int64_t first) { Check(first==9876543210ll+trial);return Seconds(); };
        entry.textures=[] { Text("texture"); };
        entry.batches=[] { Text("batch"); };
        entry.models=[] { Text("model"); };
        entry.animations=[] { Text("animation"); };
        entry.disableThreadNames=[this] { names=false; };
        entry.message=Message;
        entry.openTrace=Trace;
        entry.processMask=Available;
        entry.setMask=Pin;
        entry.clearCache=Cache;
        entry.readKeys=Read;
        entry.platform.apply=Apply;
        entry.platform.metric=Metric;
        entry.log=Text;
        entry.install=[this](GameApplicationReport callback) {
            Check(!installed && callback.write && callback.comment);
            installed=true;
        };
        entry.report.comment=Text;
        entry.report.write=Dump;
        entry.run=[this](IWinApp& app) {
            Check(!app.exitCode);
            Loop(names);
            app.exitCode=Result();
        };
    }
    int Start(int n,const char* const* args) {
        CommandLine command(n,args);
        entry.create=[&] { return std::make_unique<Launcher>(command,resources); };
        names=true;
        installed=false;
        int result=entry.Start(command,trial%3==0);
        Check(installed==(trial%3!=0));
        return result;
    }
    void Report() { entry.report(FaultCode(),&trial); }
};

// Exercise the native exception boundaries independently of the x86 image.
void Unwind() {
    struct Probe final : IWinApp {
        bool& closed;
        Probe(CommandLine& c,ResourceManager& r,bool& flag):IWinApp(c,r,{},nullptr),closed(flag) {}
        ~Probe() override { closed=true; }
        bool Initialize() override { return true; }
        void Frame() override {}
        void Shutdown() override {}
    };
    CommandLine cmd(0,nullptr);
    ResourceManager resources(nullptr,Manual());
    GameApplicationEntry entry;
    bool closed=false;
    int logs=0,installs=0;
    entry.create=[&] { return std::make_unique<Probe>(cmd,resources,closed); };
    entry.log=[&](const char*) { ++logs; };
    entry.install=[&](auto) { ++installs; };
    entry.run=[](IWinApp& app) { app.exitCode=42;throw std::runtime_error("frame"); };
    Check(entry.Start(cmd,false)==42 && logs==1 && installs==1 && closed);
    closed=false;
    entry.run=[](IWinApp&) { throw std::logic_error("outside loop handler"); };
    Check(entry.Start(cmd,false)==-1 && logs==1 && installs==2 && closed);
    closed=false;
    try { entry.Start(cmd,true);Check(false); }
    catch (const std::logic_error&) { Check(installs==2 && logs==1 && closed); }
    entry.create=[]() -> std::unique_ptr<IWinApp> { throw std::runtime_error("construct"); };
    Check(entry.Start(cmd,false)==-1 && logs==1 && installs==3);
}
} // namespace appentry
int main(int argc,char** argv) {
    appentry::Unwind();
    return appentry::Exercise<appentry::Native>(argc,argv);
}
