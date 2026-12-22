#pragma once
#include "ArmyCommand.h"
#include "BVIntSet.h"
#include "Camera.h"
#include "CameraShake.h"
#include "gpg/Geometry.h"
#include "gpg/Rect.h"
#include <memory>
#include <vector>

namespace Moho {
class Sim;
class ISimResources;
struct SimSyncLog;
class CDecalBuffer;
class SimArmy;
class Unit;

struct SimSyncDiscrepancy {
    SimChecksum local,remote;
    unsigned beat,sender;
};

// These operations cross into the army, research manager and prop factory.
// The simulation borrows the implementation, just as it borrows the entity DB.
class SimControlActions {
public:
    virtual ~SimControlActions()=default;
    virtual void Terminated(SimArmy&,unsigned sender);
    virtual void Quit(SimArmy&,unsigned sender);
    virtual void Issue(SimArmy&,const SArmyCommand&);
    virtual bool HasResearch(unsigned id);
    virtual void Research(const SResearchCommand&,bool clear);
    virtual void CreateProp(const char* name,const VTransform&,float scale,bool,bool);
    virtual void WarpUnit(Unit&,const VTransform&);
};

struct WorldParticleList;
struct SimControlState {
    // Array indices are command sources. The id stored inside a slot can differ.
    struct Player { unsigned id; int pauses; };
    std::vector<Player> players;
    unsigned rounds=0;                                                        // +0x9b0
    bool betsEnabled=false;                                                   // +0x9b8
    bool traceEnabled=false;                                                  // +0x50
    std::vector<std::string> trace;                                            // +0x44
    std::array<SimChecksum,128> history{};                                    // +0xb8
    std::vector<SimSyncDiscrepancy> discrepancies;                             // +0x8b8
    SimControlActions* actions=nullptr;
    CDecalBuffer* decals=nullptr;                                          // Sim +0x9ec, borrowed
    std::shared_ptr<WorldParticleList> mWorldParticles;                       // +0x9e4
    std::vector<CameraShake> mCameraShakes;                                   // Sim +0xa18
    bool mXMLStatsRequested=false;                                            // +0xaf0
    bool mEliminatedStats=false,mVictoryStats=false;                          // +0xaf2, +0xaf3
    std::vector<draw::Camera> mCameras;                                      // Sim +0xb1c
    std::vector<gpg::Rect2i> mFrameRects;                                     // Sim +0xa48
    std::vector<gpg::Rect2i> mSavedRects;                                     // Sim +0xa58
    bool mInputFlag=false;                                                     // Sim +0xb2c
    BVIntSet mSelection;                                                      // Sim +0xb38
    int mStatsArmy=-1;                                                        // Sim +0xaf8
    std::weak_ptr<ISimResources> mFrameResources;                             // SimSession owns the collection
    std::shared_ptr<SimSyncLog> mSyncLog;
    SimControlActions& Actions();
};

SimControlState& SIM_Control(Sim&);
WorldParticleList& SIM_WorldParticles(Sim&);                                  // 0x879530
} // namespace Moho
