#pragma once
#include "STISnapshot.h"
#include "ArmyResearch.h"
#include "ArmyScore.h"
#include "DecalBuffer.h"
#include "Sim.h"
#include "SimulationControl.h"

namespace Moho {
class Entity;
class HeightMap;
struct InputSnapshot;

struct STIUnitCreation {                                                      // 0x68c0e0
    SSTIEntityConstantData mEntity;
    SSTIUnitConstantData mUnit;
};

// Visibility changes and per-beat updates travel in separate streams.
// A newly visible entity gets both its constant and its current data.
struct SimFrame {
    unsigned mBeat=0,mFocusArmy=~0u;
    int mTick=0;
    bool mTickComplete=false;
    bool mFogOfWar=false;                                                      // +0x200
    STISnapshotVectors mUpdates;
    std::vector<SSTIEntityConstantData> mNewEntities;                          // +0x44
    std::vector<STIUnitCreation> mNewUnits;                                    // +0x54
    std::vector<EntId> mHiddenEntities;                                        // +0x84

    std::vector<SSTIArmyConstantData> mNewArmies;                             // +0x24
    std::vector<STIResearchDefinitions> mResearchDefinitions;                 // +0x124
    std::vector<ResearchChanges> mResearchChanges;                             // +0x134
    std::shared_ptr<WorldParticleList> mWorldParticles;                        // +0x144
    std::vector<SDecalInfo> mAddedDecals;                                     // +0x14c
    std::vector<unsigned> mRemovedDecals;                                     // +0x15c
    std::vector<CameraShake> mCameraShakes;                                   // +0x16c
    std::vector<ProjectileCameraFollow> mProjectileCameras;                    // +0x17c
    std::vector<DynamicLight> mNewLights;                                     // +0x19c
    std::vector<unsigned> mRemovedLights;                                     // +0x1ac
    std::vector<std::pair<EntId,std::shared_ptr<CAniPose>>> mEntityPoses;       // +0x1bc
    bool mArmyStatsSyncRequested=false,mEliminatedStats=false,mVictoryStats=false;
    bool mStopped=false;                                                       // +0x1ff
    int mRequestState=0;
    unsigned mRequestSource=0xff,mRounds=1,mRequestTarget=0xff;
    bool mBetsEnabled=false;
    std::vector<gpg::Rect2i> mRects;                                           // +0x1cc
    std::vector<std::pair<EntId,EntId>> mUnitUpgrades;                         // +0x18c
    std::vector<STISceneRequest> mSceneRequests;                              // +0x248
    std::vector<EntId> mKilledProps;                                          // +0x94
    ArmyScoreTable mArmyScores;                                               // +0x1f0
    int mPausedBy=-1;                                                         // +0x1ec
    std::string mSync;                                                        // +0x10, Lua transfer bytes
    std::vector<SimSyncDiscrepancy> mDiscrepancies;                            // +0x1dc
    std::shared_ptr<const HeightMap> mHeights;                                 // +0x218
    std::shared_ptr<ISimResources> mResources;                                 // +0x220
    std::vector<std::string> mMessages;                                       // +0x228
    std::shared_ptr<draw::DebugDraw> mCurrentRequest,mPendingRequest;          // +0x238,+0x240
};

// The publisher belongs to one simulation. Constant army data is sent once.
// Counts from the preceding frame are capacity hints for the next one.
class SimFramePublisher {
public:
    explicit SimFramePublisher(Sim& sim) : mSim(sim) {}
    SimFrame Publish(const InputSnapshot&);                                     // 0x87a3c0
    SimFrame Publish(bool force=false);
private:
    Sim& mSim;
    STIVectorCounts mCounts{};
    bool mSentArmies=false;
};

void PublishEntity(SimFrame&,Entity&);                                        // 0x7606c0
} // namespace Moho
