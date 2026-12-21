#pragma once
#include "CommandUnits.h"
#include "SkirmishPositions.h"
#include <memory>

namespace Moho {
class Sim;
class SimArmy;
class Unit;
class CPlatoon;

class AiSkirmishGlobalUtility {
public:
    AiSkirmishGlobalUtility()=default;                                        // 0x93e060, archive shell
    explicit AiSkirmishGlobalUtility(Sim&);                                  // 0x93e100
    AiSkirmishGlobalUtility(const AiSkirmishGlobalUtility&)=delete;
    AiSkirmishGlobalUtility& operator=(const AiSkirmishGlobalUtility&)=delete;
    ~AiSkirmishGlobalUtility()=default;                                        // 0x93e2c0
    static std::unique_ptr<AiSkirmishGlobalUtility> Create(Sim&);               // 0x93f610
    unsigned CachePositions(gpg::Vector3 center,int jumps,int step,bool naval); // 0x93ec90
    bool CopyPositions(unsigned,std::vector<gpg::Vector3>&) const;             // 0x93ec30
    void Activate() { mActive=true; }                                         // 0x95e4f0
    void DisableFogOfWar() { mFogOfWar=false; }                               // 0x95e500
    void Update();                                                            // 0x93e3f0
    bool TrySchedulePlatoon(CPlatoon&);                                       // 0x93e8c0
    void ProcessPlatoon();                                                    // 0x93eba0
    bool TryGrant(Unit&);                                                      // 0x93e420
    void UpdateArmies();                                                      // 0x93e4d0
    bool Schedule(Unit&);                                                     // 0x93e580
    bool ScheduleExpansion(SimArmy&);                                         // 0x93e790
    void ProcessExpansion();                                                  // 0x93e860
    void ProcessIdleUnit();                                                   // 0x93e710

    Sim* mSim=nullptr;                                                       // +0x08
    bool mActive=false;                                                      // +0x0c
    unsigned mConditionArmy=0;                                               // +0x3c
    std::vector<ScopedWeakPtr<Unit>> mPending;                              // +0x40
    int mLastTick=0;                                                         // +0x50
    bool mLandMap=true,mAmphibiousMap=true;                                 // +0xa8,+0xa9
    bool mResearchRequired=true,mFogOfWar=true;                            // +0xaa,+0xab
    CommandUnits mWaiting;                                                    // +0x10
    int mLastGranted=0;                                                       // +0x38
    std::vector<SkirmishPositions> mPositions;                                // +0x54
    std::vector<gpg::Vector3> mDepositPoints;                                 // +0x64
    std::vector<SimArmy*> mExpansionQueue;                                    // +0x74
    int mLastExpansionTick=0;                                                 // +0x84
    ScopedWeakPtr<CPlatoon> mCurrentPlatoon;                                  // +0x88
    unsigned mPlatoonWait=0;                                                  // +0x90
    std::vector<ScopedWeakPtr<CPlatoon>> mPlatoonQueue;                       // +0x94
    unsigned mLastPlatoonTick=0;                                              // +0xa4
};
} // namespace Moho
