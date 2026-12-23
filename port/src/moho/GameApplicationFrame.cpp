#include "GameApplicationFrame.h"
#include "CallTracker.h"
#include "CameraList.h"
#include "CommandLine.h"
#include "DiskWatch.h"
#include "EngineStats.h"
#include "GameApplication.h"
#include "GameStartup.h"
#include "HudController.h"
#include "TimeBar.h"
#include "UISceneConsole.h"
#include "ViewportList.h"
#include "WldSession.h"
#include "gpg/Log.h"
#include "gpg/Time.h"
#include <cstdlib>

namespace Moho {
namespace {
std::int64_t Ticks(GameApplicationHost& host) {
    return host.ticks?host.ticks():gpg::time::GetTicks();
}
} // namespace

GameApplicationFrame::GameApplicationFrame(EngineStats& target)
    :stats(target),heap(GameApplicationStats::ReadPageHeap) {}
GameApplicationFrame::GameApplicationFrame():GameApplicationFrame(EngineStats::Get()) {}

void GameApplicationFrame::BindLoop(MohoAppLoop& loop,std::function<std::uintptr_t()> driverEvent) {
    requestWake=[&loop](float ms) { loop.RequestWake(ms); };
    exitLoop=[&loop] { loop.ExitMainLoop(); };
    removeWait=[&loop,driverEvent] {
        if (auto event=driverEvent?driverEvent():0) loop.WaitSet().Remove(reinterpret_cast<HANDLE>(event));
    };
    addWait=[&loop,driverEvent] {
        if (auto event=driverEvent?driverEvent():0) loop.WaitSet().Add(reinterpret_cast<HANDLE>(event));
    };
}

void GameApplicationFrame::BindWorld(WldSession& world) {
    updateWorld=[&world](float seconds) { return world.Update(seconds); };
}

void GameApplicationFrame::BindDisk(CDiskWatchService& disk) {
    pollDisk=[&disk] { disk.Poll(); };
    millisecondsSince=[&disk](auto start) { return disk.MillisecondsSince(start); };
}

void GameApplicationFrame::BindCameras(CameraList& cameras,const STIMap& map,const CameraScene* scene) {
    advanceCameras=[&cameras,&map,scene](float fraction,float seconds) {
        cameras.Advance(map,fraction,seconds,scene);
    };
}

void GameApplicationFrame::BindScenes(ui::SceneRuntime& runtime,ui::HudController& controller) {
    scenes=[&runtime](float seconds) { runtime.ticks.Update(seconds,&runtime.stack); };
    hud=[&controller](float seconds) { controller.Update(seconds); };
    resumeMovies=[&runtime] { runtime.ResumeMovies(); };
}

double GameApplicationFrame::MillisecondsSince(GameApplicationHost& host,std::int64_t start) const {
    if (millisecondsSince) return millisecondsSince(start);
    auto elapsed=std::uint64_t(Ticks(host))-std::uint64_t(start);
    return gpg::time::TicksToMilliseconds(std::int64_t(elapsed));
}

void GameApplicationFrame::Collect(GameApplicationHost& host) {
    stats.UpdateHeap(heap?heap():GameApplicationStats::Heap{});
    if (!sampleAddressSpace || !regions) return;
    if (!sampling) { sampledAt=Ticks(host);sampling=true; }
    if (MillisecondsSince(host,sampledAt)>3000.) {
        sampledAt=Ticks(host);
        stats.AddressSpace(regions());
    }
}

bool GameApplicationFrame::Elapsed(CScApp& app,GameApplicationHost& host,float& seconds) {
    if (recording) seconds=1.f/recordingRate;
    else if (app.firstFrame) {
        app.firstFrame=false;
        seconds=0;
    } else {
        std::vector<std::string> args;
        double rate=app.Arguments().Find("/framerate",1,&args)?std::atof(args[0].c_str()):0.;
        if (rate>0.) seconds=1.f/float(rate);
        else {
            double ms=MillisecondsSince(host,app.previousTicks);
            if (ms<minimumMilliseconds) {
                if (requestWake) requestWake(minimumMilliseconds-float(ms));
                return false;
            }
            seconds=float(ms*.001);
        }
    }
    app.previousTicks=Ticks(host);
    app.durations.Push(seconds);
    return true;
}

void GameApplicationFrame::Update(CScApp& app,GameApplicationHost& host) {
    TimeBarScope scope("AppFrame");
    if (dispatchInput && dispatch) dispatch();
    Collect(host);
    if (removeWait) removeWait();
    float seconds;
    if (!Elapsed(app,host,seconds)) return;
    if (pollDisk) pollDisk();
    float step=recording?1.f/recordingRate:app.durations.Median();
    if (updateWorld && !updateWorld(step) && exitLoop) exitLoop();

    auto state=player?player():Player{};
    if (advanceCameras) advanceCameras(state.fraction,seconds);
    if (joystick) joystick(seconds);
    if (tasks) tasks();
    draw::SceneFrameTime::Update(state.tick,state.fraction,seconds);
    if (ui) ui(seconds);
    if (scenes) scenes(seconds);
    if (hud) hud(seconds);
    if (sessionFraction) sessionFraction(state.fraction);
    if (mixer) mixer(seconds);
    if (sessionPoll) sessionPoll(seconds);
    if (app.tracker) app.tracker->Tick(seconds);

    bool hidden=minimized && minimized();
    if (hidden) {
        if (state.delay) {
            float pending=state.delay();
            if (pending>0) {
                if (requestWake) requestWake(pending*1000.f);
            } else if (addWait) addWait();
        }
    } else if (render) render();
    if (!app.commandsRun) {
        if (commands) commands();
        else if (startup) startup->Run(app.Arguments());
        app.commandsRun=true;
    }
    if (app.minimized!=hidden) {
        if (mute) mute(hidden);
        if (pauseUI) pauseUI(hidden);
        if (resumeMovies) resumeMovies();
        if (reportMinimized) reportMinimized(hidden);
        else gpg::LOG_Printf("Minimized %s",hidden?"true":"false");
    }
    app.minimized=hidden;
}
} // namespace Moho
