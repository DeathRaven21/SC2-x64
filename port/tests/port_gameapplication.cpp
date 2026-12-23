#include "GameApplication.h"
#include "GameDisplay.h"
#include "GameWindow.h"
#include "CommandLine.h"
#include "LocalGameDirectories.h"
#include "ResourceManager.h"
#include "gameapplication_fixture.h"

namespace gameapp {
using namespace Moho;
struct BaseLauncher : IWinApp {
    using IWinApp::IWinApp;
    bool Initialize() override { return false; }
    void Frame() override {}
    void Shutdown() override {}
};
struct Native {
    CommandLine command{0,nullptr};
    ResourceManager resources;
    GameWindowHost window;
    WSupComFrame frame{window,"Frame",{}, {},0};
    GameApplicationHost host;
    GameDisplayHost display;
    GameDisplayHost::Context mode;
    std::unique_ptr<CScApp> app;
    Native():resources(nullptr,ManualHooks()) {
        mode.heads.resize(2);
        host.ticks=Ticks;
        display.context=[this]() -> const auto& { ++contexts;return mode; };
    }
    static ResourceHooks ManualHooks() { ResourceHooks hooks;hooks.manual=true;return hooks; }
    void Base(std::string a,std::string b,bool) {
        auto base=std::make_unique<BaseLauncher>(command,resources,DiskBootstrapServices{},nullptr,
                                                a.c_str(),b.c_str());
        a.clear();b.clear();
        Names(base->ProgramName(),base->ClassName(),base->LoggingToStream(),
              base->DefaultHook04(1,2),base->BlockSystemKeys());
    }
    void Begin() {
        auto& paths=GamePathNames::Get();
        paths={"old","prior-game-directory","prev"};
        app=std::make_unique<CScApp>(command,resources,DiskBootstrapServices{},nullptr,host);
        Names(app->ProgramName(),app->ClassName(),app->LoggingToStream(),app->DefaultHook04(3,4),false);
        State(app->screenSaver,app->commandsRun,app->minimized,app->mainWindow,app->secondaryWindow,
              app->firstFrame,app->previousTicks,bool(app->tracker),app->product.data());
        Directories(paths.publisher,paths.game,paths.prefix);
        Check(!app->durations.Count() && app->durations.Median()==0);
    }
    void Activate(bool renderer,bool fullscreen,bool present,bool active) {
        mode.heads[0].fullscreen=fullscreen;
        mode.heads[1].fullscreen=!fullscreen;
        host.display=renderer?&display:nullptr;
        app->mainWindow=present?&frame:nullptr;
        frame.active=active;
        AppLauncher& launcher=*app;
        Keys(launcher.BlockSystemKeys());
    }
    void Push(float f) {
        auto& history=app->durations;
        history.Push(f);
        Sample(history.Count(),floats::Bits(history.Median()));
    }
    void End(unsigned i) {
        if (i&2) {
            app->durations.Clear();
            Check(!app->durations.Count());
            Push(.25f);
        }
        app.reset();
    }
};
} // namespace gameapp

int main(int argc,char** argv) { return gameapp::Run<gameapp::Native>(argc,argv); }
