#pragma once
#include "ArmyScore.h"
#include "SelectionConsole.h"
#include <functional>
#include <memory>
#include <vector>

struct lua_State;
namespace Moho {
class CameraImpl;
class CameraList;
class CWldTerrainRes;
class ISimResources;
struct IWorldParticles;
struct SessionRestartData;
struct LaunchInfoBase;
struct SessionPhase;
struct SimFrame;
class UIState;
struct UserMeshSight;
struct WorldOrderServices;
namespace draw { class SceneLights; class GroundDecals; }

// One user session owns these values. Rendering and shell objects are
// borrowed and may be absent when running without a display.
struct UserFrameServices {
    struct Bet {
        int state=0;
        unsigned source=0xff,rounds=1,target=0xff;
    } request;                                                                // +0x494
    bool betsEnabled=false;                                                    // +0x4a4
    std::shared_ptr<ISimResources> resources;                                   // +0x440
    std::shared_ptr<SavedSelectionSets> selections;                             // +0x558
    const SessionRestartData* start=nullptr;                                   // +0x4a8..0x4be
    CWldTerrainRes* terrain=nullptr;
    CameraList* cameras=nullptr;
    IWorldParticles* particles=nullptr;
    draw::GroundDecals* decals=nullptr;
    draw::SceneLights* lights=nullptr;
    SessionPhase* phase=nullptr;
    UIState* ui=nullptr;
    bool exitOnGameOver=false,restartOnGameOver=false;
    std::function<void()> endManager,gameOver,exitApplication,controllerBeat;
    std::function<void(const Bet&)> requestStart,requestEnd;
    std::function<void(const char*)> message;
    std::function<void(int,const std::vector<std::string>&)> desync;
    std::function<void(ArmyScoreTable)> eliminated,victory;

    WorldOrderServices* placement=nullptr;                                   // borrowed from WldPlayerState
    bool uiHidden=false;                                                      // +0x560

    void Prepare(LaunchInfoBase&);
    CameraImpl* Begin(const SimFrame&,bool firstStop);
    void Visuals(const SimFrame&) const;
    void Sync(const SimFrame&,UserOrderContext&,CameraImpl*) const;
    void UpdateWorld(const SimFrame&,const UserMeshSight&,UserOrderContext&,bool firstStop);
    void NotifyBeat() const;
    void Scores(const SimFrame&,const ArmyScoreTable&) const;
};
} // namespace Moho
