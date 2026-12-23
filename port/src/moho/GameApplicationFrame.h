#pragma once
#include "GameApplicationStats.h"
#include <functional>

namespace Moho {
class CameraList;
class CScApp;
class CDiskWatchService;
class MohoAppLoop;
class WldSession;
class STIMap;
struct CameraScene;
struct GameApplicationHost;
struct GameStartup;
namespace ui { class HudController;class SceneRuntime; }

// The launcher supplies dynamic session state after each world update.
// A player can appear or disappear while the startup queue is serviced.
struct GameApplicationFrame {
    explicit GameApplicationFrame(EngineStats&);
    GameApplicationFrame();
    struct Player {
        int tick=0;
        float fraction=0;
        std::function<float()> delay;
    };
    GameApplicationStats stats;
    bool dispatchInput=false,sampleAddressSpace=false,recording=false;
    float minimumMilliseconds=10,recordingRate=30;
    std::function<GameApplicationStats::Heap()> heap;
    std::function<std::vector<GameApplicationStats::Region>()> regions;
    std::function<double(std::int64_t)> millisecondsSince;
    std::function<void(float)> requestWake;
    std::function<void()> dispatch,pollDisk,removeWait,addWait,exitLoop;
    std::function<bool(float)> updateWorld;
    std::function<Player()> player;
    std::function<void(float,float)> advanceCameras;
    std::function<void(float)> joystick;
    std::function<void()> tasks;
    std::function<void(float)> ui,scenes,hud,sessionFraction,mixer,sessionPoll;
    std::function<bool()> minimized;
    std::function<void()> render,commands,resumeMovies;
    std::function<void(bool)> mute,pauseUI,reportMinimized;
    const GameStartup* startup=nullptr;

    void BindLoop(MohoAppLoop&,std::function<std::uintptr_t()> driverEvent);
    void BindWorld(WldSession&);
    void BindDisk(CDiskWatchService&);
    void BindCameras(CameraList&,const STIMap&,const CameraScene* scene=nullptr);
    void BindScenes(ui::SceneRuntime&,ui::HudController&);
    void Update(CScApp&,GameApplicationHost&);                                  // 0xc9e030
private:
    bool sampling=false;
    std::int64_t sampledAt=0;
    double MillisecondsSince(GameApplicationHost&,std::int64_t) const;
    void Collect(GameApplicationHost&);
    bool Elapsed(CScApp&,GameApplicationHost&,float& seconds);
};
} // namespace Moho
