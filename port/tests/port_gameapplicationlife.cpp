#include "GameApplicationLifecycle.h"
#include "CallTracker.h"
#include "CommandLine.h"
#include "GameApplication.h"
#include "GameDisplay.h"
#include "GameWindow.h"
#include "ResourceManager.h"
#include "UserPrefs.h"
#include "gpg/AllocationProfile.h"
#include "gameapplicationlife_fixture.h"

namespace applife {
using namespace Moho;
struct InputDevice : gpg::ial::Device {
    gpg::ial::DeviceContext empty;
    gpg::ial::DeviceContext& GetContext() override { return empty; }
    U Status() const override { return 0; }
    U Poll() override { std::abort(); }
    void Refresh() override { std::abort(); }
};
struct Native : CallTrackerHost {
    static ResourceHooks ManualHooks() { ResourceHooks hooks;hooks.manual=true;return hooks; }
    ResourceManager resources{nullptr,ManualHooks()};
    CUserPrefs prefs;
    InputDevice input;
    gpg::AllocationProfiles profiles;
    std::vector<char> memory=std::vector<char>(CallTracker::Capacity);
    Handle CreateMapping(const char*,unsigned bytes,bool& exists) override {
        Check(bytes==memory.size());exists=false;return Mapped()?5:0;
    }
    char* Map(Handle file,unsigned n) override { Check(file==5 && n==memory.size());return memory.data(); }
    Handle CreateMutexHandle(const wchar_t*,unsigned&) override { return 6; }
    void Close(Handle h) override { Check(h==5 || h==6);if (h==5) FileClose();else Mutex(); }
    void Unmap(char* view) override { Check(view==memory.data());UnmapView(); }
    unsigned TryWait(Handle) override { std::abort(); }
    void Release(Handle) override { std::abort(); }
    void Step(int argc,const char* const* argv) {
        CommandLine command(argc,argv);
        GameWindowHost primary,secondary;
        GameDisplayHost display;
        GameApplicationLifecycle lifecycle;
        GameApplicationHost host;
        host.lifecycle=&lifecycle;
        host.display=&display;
        host.ticks=[] { return 333; };
        CScApp app(command,resources,DiskBootstrapServices{},nullptr,host);
        app.screenSaver=Saver();
        lifecycle.createInput=[&](auto& context) -> gpg::ial::Device* {
            Check(context.GetApi()==gpg::ial::DeviceContext::XInput && !context.GetControllerCount());
            Event("input");return Input()?&input:nullptr;
        };
        lifecycle.destroyInput=[&] { Check(lifecycle.input==&input);Event("remove"); };
        Check(app.CreateInput()==Input() && bool(lifecycle.input)==Input());
        auto main=Main()?std::make_unique<WSupComFrame>(primary,"one",WindowPoint{},WindowSize{},0):nullptr;
        auto second=Second()?std::make_unique<WSupComFrame>(secondary,"two",WindowPoint{},WindowSize{},0):nullptr;
        display.mainWindow=app.mainWindow=main.get();
        app.secondaryWindow=second.get();
        if (Tracker()) {
            app.tracker=std::make_unique<CallTracker>(profiles,this);
            Check(app.tracker->Start()==Mapped());
        }
        lifecycle.restoreScreenSaver=Restore;
        lifecycle.shutdownWorld=[&] { Check(!app.tracker);Tracking(1);Event("world"); };
        lifecycle.shutdownFrontend=Frontend;
        if (UI()) lifecycle.releaseUI=Views;
        lifecycle.clearScenes=Scenes;
        lifecycle.shutdownLoader=Loader;
        if (Movie()) lifecycle.shutdownMovies=Movies;
        lifecycle.shutdownGraphics=Graphics;
        if (Mixer()) lifecycle.releaseMixer=Mix;
        lifecycle.finishAudioProfile=Finish;
        if (Prefs()) {
            prefs.SetLocation("test",File()?"private-memory":"");
            prefs.save=[](auto&) { Save(); };
            lifecycle.prefs=&prefs;
        }
        primary.destroy=[] { Event("primary"); };
        secondary.destroy=[] { Event("second"); };
        lifecycle.releaseFrame=[&](auto& frame) {
            Check(!display.mainWindow);
            if (main.get()==&frame) main.reset();
            else { Check(second.get()==&frame);second.reset(); }
        };
        display.clip=[](auto* bounds) { Check(!bounds);Clip(); };
        bool called=false;
        host.shutdown=[&] { called=true; };
        app.Shutdown();
        Check(called && !mutexClosed && !fileClosed && !unmapped);
        host.shutdown={};
        app.Shutdown();
        Check(!main && !second && !app.mainWindow && !app.secondaryWindow && !lifecycle.input);
    }
};
} // namespace applife
int main(int argc,char** argv) { return applife::Run<applife::Native>(argc,argv); }
