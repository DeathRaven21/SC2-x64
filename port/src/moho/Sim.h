#pragma once
#include "RandomStream.h"
#include "PhysConstants.h"
#include "STIStates.h"
#include "STISound.h"
#include "STISceneRequest.h"
#include "DynamicLight.h"
#include <memory>
#include "SimConsoleState.h"
#include "Task.h"
#include "ScopedWeakPtr.h"
#include <vector>
#include <utility>
#include <deque>
#include <list>
#include <cstdio>
#include "gpg/DListNode.h"
#include "gpg/MD5.h"

struct lua_State;

namespace Moho {
namespace draw { struct Camera; struct DebugDraw; }
class RDebugOverlay;
class Unit;
class Entity;
class CAniPose;
class EntityDB;
struct PathGrids;
class CCommandDB;
class CResearchCmdDB;
class CommandTaskServices;
class IEffectManager;
class CommandTaskActions;
class SimArmy;
class SimBeatServices;
class SimSpawnService;
struct SimControlState;
class NavigationGroupPlanner;
class STIMap;
struct BuildOccupancy;
class RRuleGameRules;
class ISimResources;
class AiMarkerUtility;
using ScenarioGraphs=AiMarkerUtility;
class AiSkirmishGlobalUtility;
class AiConstructionUtility;

struct ProjectileCameraFollow {                                              // 0x7907c0
    EntId launcher;
    EntId projectile;
    float timeout;
};
static_assert(sizeof(ProjectileCameraFollow)==12);

// Simulation components used by the entity tick and target selection.
// The rules and random stream are borrowed, as in the original Sim.
class Sim {
public:
    Sim() { mSync.Init(); }
    Sim(const Sim&)=delete;
    Sim& operator=(const Sim&)=delete;
    ~Sim() { while (!mDirty.Empty()) mDirty.mNext->Unlink(); }
    std::FILE* mLogFile=nullptr;                                              // +0x24
    gpg::MD5Context mSync{};                                                  // +0x58
    RRuleGameRules* mRules=nullptr;                                             // +0x8cc
    const STIMap* mMap=nullptr;                                                // +0x8d0
    lua_State* mLua=nullptr;                                                  // +0x8dc
    int mTick=0;                                                               // +0x920
    CRandomStream* mRandom=nullptr;                                            // +0x924
    const BuildOccupancy* mOccupancy=nullptr;                                // +0x928
    std::vector<SimArmy*> mArmies;                                            // +0x938
    CTaskStage mTaskStage;                                                    // +0x980
    EntityDB* mEntities=nullptr;                                               // +0x9cc
    CCommandDB* mCommandManager=nullptr;                                       // +0x9d0
    unsigned mCommandSequence=0;                                              // +0x9d8
    std::deque<Entity*> mDestroyed;                                            // +0xac8
    gpg::DListNode mDirty;                                                     // +0xae8
    CommandTaskServices* mCommandTasks=nullptr;                               // borrowed
    SimConsoleState mConsole;
    CommandTaskActions* mCommandActions=nullptr;                              // borrowed
    bool mOthersEjected=false;                                                 // +0x8fc
    const PathGrids* mPathGrids=nullptr;                                      // +0x92c, borrowed
    bool mWaterChecks=false;                                                  // 0x18ca50d
    unsigned mBeat=0;                                                        // +0x918
    bool mBeatComplete=false;                                                // +0x91c
    bool mStopped=false;                                                     // +0x8fd
    int mPausedBy=-1;                                                        // +0x900
    bool mSingleStep=false,mTickComplete=false;                              // +0x904,+0x905
    bool mArmyStatsSyncRequested=false;                                       // +0xaf1
    int mRequestState=0;                                                     // +0x9a8
    unsigned mRequestSource=0xff,mRequestTarget=0xff;                         // +0x9ac,+0x9b4
    std::shared_ptr<draw::DebugDraw> mPendingRequest,mCurrentRequest;          // +0x9bc,+0x9c4
    CTaskStage mStage958,mStage96C,mStage994;
    NavigationGroupPlanner* mGroupPlanner=nullptr;                            // +0x930, borrowed
    SimBeatServices* mBeatServices=nullptr;                                   // borrowed
    ISimResources* mResources=nullptr;                                        // +0x8d4, borrowed
    SimSpawnService* mSpawn=nullptr;                                         // borrowed
    std::shared_ptr<SimControlState> mControl;
    CResearchCmdDB* mResearchCommands=nullptr;                                 // +0x9d4, borrowed
    std::unique_ptr<SPhysConstants> mPhysConstants=std::make_unique<SPhysConstants>(); // +0xab8
    IEffectManager* mEffects=nullptr;                                           // +0x8c8 effect methods, borrowed
    unsigned mFocusArmy=~0u,mPreviousFocusArmy=~0u;                          // +0xb18,+0x9e0
    ScenarioGraphs* mGraphs=nullptr;                                          // +0x8f4, borrowed
    AiSkirmishGlobalUtility* mSkirmish=nullptr;                               // +0x8f8, borrowed
    std::vector<ProjectileCameraFollow> mProjectileCameras;                  // +0xa08
    std::vector<DynamicLight> mNewLights;                                      // +0xa88
    std::vector<unsigned> mRemovedLights;                                      // +0xa98
    STISoundRequests mSounds;                                                 // +0xa68
    AiConstructionUtility* mConstruction=nullptr;                            // +0x8f0, borrowed
    std::list<Entity*> mShields;                                             // +0xabc, borrowed
    std::vector<std::pair<EntId,std::shared_ptr<CAniPose>>> mEntityPoses;       // +0xa38
    const draw::Camera* mDebugCamera=nullptr;                                 // +0xb20, borrowed
    std::vector<std::shared_ptr<RDebugOverlay>> mDebugOverlays;               // owns the overlays on the +0x9f0 listener ring
    ScopedWeakPtr<Unit> mDebugUnit;                                           // +0xb58
    std::vector<std::pair<EntId,EntId>> mUnitUpgrades;                         // +0xa28, old and replacement IDs
    std::vector<STISceneRequest> mSceneRequests;                              // +0xa78
    void QueueUnitUpgrade(EntId from,EntId to);                               // 0x7d9f80
    const draw::Camera* DebugCamera() const { return mDebugCamera; }          // 0x730800
    void QueueEntityPose(EntId,const std::shared_ptr<CAniPose>&);             // 0x76bd10
    draw::DebugDraw& PendingDraw();                                           // 0x879430
};
} // namespace Moho
