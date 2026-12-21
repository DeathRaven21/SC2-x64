#include "../src/moho/IWinApp.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/ResourceManager.h"
#include "../src/moho/ThreadDispatch.h"
#include "gpg/RType.h"
#include <sstream>
#include "appboot_fixture.h"

namespace appboot {
using namespace Moho;

struct Startup : IWinApp {
    using IWinApp::IWinApp;
    bool Initialize() override { return Bootstrap(); }
    void Frame() override { std::abort(); }
    void Shutdown() override { std::abort(); }
    bool BlockSystemKeys() const override { return false; }
};
struct History : gpg::LogTarget {
    void OnMessage(int,const std::string&,const std::vector<std::string>&,int) override {}
};
static unsigned active;
struct Sink : std::ostringstream {
    Sink() { ++active; }
    ~Sink() override { --active; }
};
static ResourceManager* resources;
static void VerifyStart() {
    History history;
    Check(MainThreadDispatcher().IsCurrentThread() && gpg::LOG_ReplayHistory(history));
}
static std::unique_ptr<std::ostream> OpenFile(const char* path,std::ios::openmode mode) {
    VerifyStart();
    Check(mode==(std::ios::out|std::ios::trunc));
    auto out=std::make_unique<Sink>();
    if (!Open(path)) out->setstate(std::ios::failbit);
    return out;
}
static gpg::MemBuffer<const char> FileView(const char* path) {
    VerifyStart();
    ResourceTime wake{};
    Check(resources->Pump(wake)==ResourceManager::Step::Idle);
    Check(gpg::RTYPE_FindNamed("unsigned int")!=nullptr);
    const char* code=Read(path);
    return gpg::CopyMemBuffer(code,unsigned(std::strlen(code)));
}
static void Exercise(int argc,const char* const* argv) {
    CommandLine command(argc,argv);
    DiskBootstrapServices disk{};
    disk.commandText=Command;
    disk.read=FileView;
    ResourceHooks hooks;
    hooks.manual=true;
    ResourceManager manager(nullptr,hooks);
    resources=&manager;
    {
        Startup app(command,manager,disk,OpenFile);
        auto ok=app.Initialize();
        Check((DISK_GetFileSystem()!=nullptr)==ok && active==unsigned(app.LoggingToStream()));
        std::printf(" %d%d",int(ok),int(app.LoggingToStream()));
        DISK_SetFileSystem({});
    }
    resources=nullptr;
    Check(!active);
}

static Sink* first;
static std::unique_ptr<std::ostream> Duplicate(const char*,std::ios::openmode) {
    auto sink=std::make_unique<Sink>();
    if (!first) first=sink.get();
    return sink;
}
static void RepeatBoot() {
    static const char* args[]{"app","/log","test"};
    CommandLine command(3,args);
    DiskBootstrapServices disk{};
    disk.commandText=Command;
    disk.read=[](const char*) { return gpg::MemBuffer<const char>(gpg::CopyMemBuffer("path={}",7)); };
    ResourceHooks hooks;
    hooks.manual=true;
    ResourceManager manager(nullptr,hooks);
    {
        Startup app(command,manager,disk,Duplicate);
        Check(app.Initialize() && app.Initialize() && active==1);
        gpg::LOG_Write(1,"repeat");
        Check(first->str()=="info: repeat\r\n");
        DISK_SetFileSystem({});
    }
    first=nullptr;
    Check(!active);
}
} // namespace appboot

int main(int argc,char** argv) {
    int status=appboot::Run(argc>1?unsigned(std::atoi(argv[1])):512);
    appboot::RepeatBoot();
    return status;
}
