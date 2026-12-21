#pragma once
#include "gpg/DListNode.h"

namespace Moho {
class Entity;
class Sim;
class SimArmy;
class Unit;
class IAiReconDB;

class SimBeatListener : public gpg::DListNode {
public:
    virtual ~SimBeatListener() { Unlink(); }
    virtual void BeatComplete(Sim&)=0;                                       // +0xc
};

class SimSkirmishUpdates {
public:
    virtual ~SimSkirmishUpdates()=default;
    virtual void UpdateArmies()=0;                                           // 0x93e4d0
    virtual void UpdateQueue40()=0;                                          // 0x93e710
    virtual void UpdateQueue74()=0;                                          // 0x93e860
    virtual void UpdateQueue94()=0;                                          // 0x93eba0
};

// Borrowed interfaces to the parts of a running game outside the beat driver.
// A skipped tick still has a rules call, a destruction pass and a beat tail.
class SimBeatServices {
public:
    virtual ~SimBeatServices();
    virtual void BindRules(Sim&)=0;                                          // rules +0x10
    virtual void TickArmy(SimArmy&);                                         // army +0x48
    virtual void UpdatePaths(int tick)=0;                                    // 0xb4d9c0
    virtual void UpdateRecon(IAiReconDB&,unsigned period)=0;                  // +0x4, +0x8 if period is zero
    virtual void AfterRecon()=0;                                             // controller +0x38
    virtual void CleanupUnit(Unit&);                                          // 0x79b240
    virtual void DestroyEntity(Entity&);                                     // entity +0x98
    virtual void AfterEntities()=0;                                          // controller +0x40
    virtual void UpdateDecals(Sim&);                                         // 0x8b1180
    virtual void UpdateChecksum(Sim&)=0;                                      // 0x87de60

    SimSkirmishUpdates* mSkirmish=nullptr;                                   // +0x8f8
    gpg::DListNode mListeners;                                                // +0x9f0
};

void SIM_SortDirtyEntities(Sim&);                                             // 0x8892f0
void SIM_Advance(Sim&,unsigned delta);                                        // 0x87d830
} // namespace Moho
