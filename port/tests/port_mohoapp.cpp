#include "../src/moho/MohoApp.h"
#include "../src/moho/ResourceManager.h"
#include "gpg/Time.h"
#include "mohoapp_fixture.h"
#include <stdexcept>

namespace appcase {
static Moho::MohoAppLoop* loop;
static Moho::Console commands;
static bool failStart,throwFrame;
static void Exit(unsigned mode) {
    if (!mode) loop->ExitMainLoop();
    else if (mode==1) commands.Execute("exit");
    else loop->App()->ExitMainLoop();
}
static void Request(float ms) { loop->RequestWake(ms); }
static bool Running() { return loop->App()->Running(); }
static bool Consume(int code,unsigned message,unsigned key) {
    return loop->ConsumeSystemKey(code,message,key);
}
struct Task : Moho::CTask {
    explicit Task(bool after) : CTask(nullptr),after(after) {}
    int Execute() override { StageTick(after);return 1; }
    bool after;
};
static void Stages() {
    loop->BeforeEvents().NewThread(new Task(false),true);
    loop->AfterFrame().NewThread(new Task(true),true);
}
struct Game : Moho::AppLauncher {
    bool Initialize() override {
        Check(loop->Launcher()==this);
        return appcase::Initialize();
    }
    void Frame() override {
        if (throwFrame) throw std::runtime_error("test frame error");
        appcase::Frame();
    }
    void Shutdown() override { appcase::Shutdown(); }
    bool BlockSystemKeys() const override { return Block(); }
};
struct Host : Moho::MohoAppHost,Moho::AppWindowHost {
    std::int64_t Ticks() override { return ticks; }
    bool BeginInput() override { return Begin(); }
    void EndInput() override { End(); }
    bool StartGui() override {
        if (failStart) return false;
        appcase::StartGui();
        return true;
    }
    void CheckGuiVersion(int major,int minor,bool debug) override { Version(major,minor,debug); }
    void ConstructGuiApp() override { Construct(); }
    void DestroyGuiApp() override { Destroy(); }
    bool QueryPlatform(unsigned& platform) override { return Platform(platform); }
    void InitializeControls() override { Emit('c'); }
    void InitializeCom() override { Emit('m'); }
    void InitializeSymbols() override { Emit('y'); }
    void InitializeExceptions() override { Emit('x'); }
    void RequestExit(unsigned status) override { DeniedExit(status); }
    void FloatControl(unsigned value,unsigned mask) override {
        Check(loop->App()->ExitOnFrameDelete());
        appcase::FloatControl(value,mask);
    }
    void SleepAlertable(unsigned ms) override { Sleep(ms,true); }
    bool Pending() override { return appcase::Pending(); }
    void Dispatch() override { appcase::Dispatch(); }
    bool ProcessIdle() override { return Idle(); }
    void ShutdownManagedWindows() override { Emit('w'); }
    void ShutdownSymbols() override { Emit('z'); }
    void OnExit() override { Emit('O'); }
    void StopGui() override { appcase::StopGui(); }
    int Dialog(Handle owner,const wchar_t* text,const wchar_t* title,unsigned flags) override {
        Check(!owner);
        Notice(title,text,flags);
        return 1;
    }
    bool FormatAvailable(unsigned) override { std::abort(); }
    bool OpenClipboardFor(Handle) override { std::abort(); }
    void CloseClipboardForApp() override { std::abort(); }
    Handle GetData(unsigned) override { std::abort(); }
    bool ClearClipboard() override { std::abort(); }
    bool PublishData(unsigned,Handle) override { std::abort(); }
    Handle Allocate(unsigned,std::size_t) override { std::abort(); }
    wchar_t* Lock(Handle) override { std::abort(); }
    void Unlock(Handle) override { std::abort(); }
    void Release(Handle) override { std::abort(); }
};

static void Exercise() {
    Game game;
    Host host;
    Moho::ResourceHooks hooks;
    hooks.manual=true;
    Moho::ResourceManager resources(nullptr,hooks);
    resources.Initialize();
    Moho::AppWindowServices windows(host);
    {
        Moho::MohoAppLoop owner(host,commands,windows,resources,{Affinity,Pin},
                                {CreateWait,CloseWait,NoSignal,Wait});
        loop=&owner;
        auto* cmd=commands.Find("exit");
        Check(cmd && !std::strcmp(cmd->Help(),"Exit the application."));
        Check(!loop->App() && !loop->Launcher());
        loop->Run(trial%17?&game:nullptr);
        Check(!loop->Launcher() && !loop->ConsumeSystemKey(0,0x100,0x5b));
        Check((loop->App()!=nullptr)==(trial%17==1));
        Moho::ResourceTime wake{};
        resourceStopped=resources.Pump(wake)==Moho::ResourceManager::Step::Stopped;
    }
    loop=nullptr;
    Check(!commands.Find("exit") && !Moho::TaskInstanceCount() && !Moho::TaskThreadInstanceCount());
}

static void NativeErrors() {
    quiet=true;
    trial=4;
    failStart=true;
    Exercise();
    Check(!resourceStopped && !input && !gui && !post);
    failStart=false;
    throwFrame=true;
    Exercise();
    Check(resourceStopped && !input && !gui && post);
    throwFrame=false;
    quiet=false;
}
} // namespace appcase

int main(int argc,char** argv) {
    gpg::time::gFrequency=1000000;
    gpg::time::gSecondsPerTick=1.f/1000000.f;
    appcase::NativeErrors();
    return appcase::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
