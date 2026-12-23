#include "GameApplication.h"
#include "GameApplicationFrame.h"
#include "CommandLine.h"
#include "ResourceManager.h"
#include "ViewportList.h"
#include "gameapplicationframe_fixture.h"
#include "gameapplicationstats_native.h"

namespace appframe {
using namespace Moho;
struct Native {
    static ResourceHooks ManualHooks() { ResourceHooks hooks;hooks.manual=true;return hooks; }
    EngineStats stats;
    ResourceManager resources{nullptr,ManualHooks()};
    GameApplicationFrame frame{stats};
    CommandLine command{0,nullptr};
    GameApplicationHost host;
    std::unique_ptr<CScApp> app;
    static GameApplicationStats::Heap Heap() {
        auto data=Totals();
        return {data[0],data[1],data[2],data[3],data[4]};
    }
    static void TickUI(float dt) { Seconds('u',dt); }
    static void Pause(bool value) { Flag('p',value); }
    Native() {
        host.frames=&frame;
        host.ticks=Now;
        frame.dispatch=[] { Trace('D'); };
        frame.regions=[] { return appstats::NativeRegions(appstats::Regions(trial)); };
        frame.millisecondsSince=[](std::int64_t) { return Elapsed(); };
        frame.requestWake=Wake;
        frame.removeWait=[] { if (Driver()) Trace('-'); };
        frame.addWait=[] { Check(Driver());Trace('+'); };
        frame.pollDisk=[] { Trace('F'); };
        frame.updateWorld=World;
        frame.exitLoop=[] { Trace('E'); };
        frame.player=[] {
            if (!Player()) return GameApplicationFrame::Player{};
            return GameApplicationFrame::Player{Tick(),Fraction(),Delay};
        };
        frame.advanceCameras=Cameras;
        frame.joystick=[](float dt) { Seconds('j',dt); };
        frame.tasks=[] { Trace('T'); };
        frame.scenes=[](float dt) { Seconds('s',dt); };
        frame.hud=[](float dt) { Seconds('h',dt); };
        frame.sessionFraction=[](float f) { Seconds('f',f); };
        frame.mixer=[](float dt) { Seconds('m',dt); };
        frame.sessionPoll=[](float dt) { Seconds('n',dt); };
        frame.minimized=Hidden;
        frame.render=[] { Trace('R'); };
        frame.commands=[] { Trace('A'); };
        frame.mute=[](bool value) { Flag('M',value); };
        frame.resumeMovies=[] { Trace('V'); };
        frame.reportMinimized=[](bool value) { Log("Minimized %s",value?"true":"false"); };
    }
    void Begin(int argc,const char* const* argv) {
        command=CommandLine(argc,argv);
        app=std::make_unique<CScApp>(command,resources,DiskBootstrapServices{},nullptr,host);
    }
    void Frame() {
        frame.recording=Recording();
        frame.recordingRate=Rate();
        frame.minimumMilliseconds=Minimum();
        frame.dispatchInput=Input();
        frame.sampleAddressSpace=Sample();
        frame.heap=HasHeap()?Heap:nullptr;
        frame.ui=UI()?TickUI:nullptr;
        frame.pauseUI=UI()?Pause:nullptr;
        app->Frame();
        using Clock=draw::SceneFrameTime;
        State(app->commandsRun,app->minimized,app->firstFrame,U(app->previousTicks),
              U(app->previousTicks>>32),app->durations.Count(),Bits(app->durations.Median()),
              Clock::tick,Bits(Clock::fraction),Bits(Clock::seconds));
    }
    void Dump(U index) { appstats::Dump(stats,index); }
    ~Native() {
        bool called=false;
        host.frame=[&called] { called=true; };
        if (app) { app->Frame();Check(called); }
    }
};
} // namespace appframe
int main(int argc,char** argv) { return appframe::Run<appframe::Native>(argc,argv); }
