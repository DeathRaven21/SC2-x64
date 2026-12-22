#pragma once
#include "BuildTemplate.h"
#include "SceneTargets.h"
#include "Task.h"
#include "UserWorldView.h"
#include "VisionDB.h"

namespace Moho {
class CDiskWatchHost;
struct LaunchInfoBase;
struct SessionRestartData;
class UserFrameReceiver;

// The launch record can move to the simulation worker. Snapshot the player
// fields on the UI thread and keep the map and Lua state alive through teardown.
struct WldPlayerState {
    WldPlayerState(const LaunchInfoBase&,const SessionRestartData&,const STIMap&,
                   lua_State* game,lua_State* user,CDiskWatchHost*);          // 0xa88330
    void Attach(UserFrameReceiver&);
    WldPlayerState(const WldPlayerState&)=delete;
    WldPlayerState& operator=(const WldPlayerState&)=delete;

    const SessionRestartData& start;
    CTaskStage tasks;                                                        // +0x2c
    draw::SceneMapBinding scene;
    BuildTemplate buildTemplate;                                              // +0x108
    VisionDB vision;                                                          // +0x3e0
    std::size_t armyCount;                                                    // +0x404
    WorldOrderServices placement;                                             // +0x41c
    LuaObject scenario;                                                       // +0x460
    bool betsEnabled;                                                         // +0x4a4
    bool allowObservers;                                                      // +0x4bf
    unsigned focus;                                                          // +0x4c0, +0x4c4
    gpg::Vector3 center;                                                      // +0x510
    bool flag530,flag531=true;
};
} // namespace Moho
