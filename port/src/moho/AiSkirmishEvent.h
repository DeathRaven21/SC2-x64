#pragma once
#include "SkirmishPositions.h"
#include "EntityCategory.h"
#include "SkirmishTypes.h"
#include "Task.h"
#include <memory>
#include "gpg/Geometry.h"
#include <map>
#include <cstdint>
#include <string>
#include <vector>

namespace Moho {
class Unit;
class CAiBrain;
class ReconBlip;
class SimArmy;
class CPlatoon;
class AiSkirmishBase;
class RAiSkirmishResponseBlueprint;
struct AiSkirmishEvent;

struct AiSkirmishResponse {
    virtual ~AiSkirmishResponse()=default;
    void Trigger();                                                           // 0x934db0
    virtual void Apply();                                                      // 0x934e20
    CAiBrain* mBrain=nullptr;                                                 // +0x04
    bool mExhausted=false;                                                    // +0x08
    unsigned mUnknown0C=0;                                                    // +0x0c
    int mCount=0;                                                             // +0x10
    std::vector<AiSkirmishEvent*> mEvents;                                    // +0x14
    const RAiSkirmishResponseBlueprint* mBlueprint=nullptr;                     // +0x24
};

struct AiSkirmishEvent {
    AiSkirmishEvent()=default;                                                 // 0x934720
    explicit AiSkirmishEvent(const RAiSkirmishEventBlueprint&);                // 0x934790
    void Test(CAiBrain&);                                                      // 0x9348b0
    bool mTriggered=false;                                                    // +0x08
    unsigned mUnknown0C=0;                                                    // +0x0c
    EntityCategory mCategory;                                                  // +0x10
    int mCount=0;                                                             // +0x38
    AiSkirmishBase* mBase=nullptr;                                            // +0x3c
    RAiSkirmishEventBlueprint mSpec;                                           // +0x40
    std::vector<AiSkirmishResponse*> mResponses;                              // +0xa8
    void Notify();                                                            // 0x934870
};

class AiSkirmishEventManager : public CTask {
public:
    AiSkirmishEventManager();                                                 // 0x9355c0
    explicit AiSkirmishEventManager(CAiBrain&);                                // 0x9356a0
    ~AiSkirmishEventManager() override=default;                                 // 0x9357b0
    void Start(CAiBrain&);
    int Execute() override;                                                   // 0x9358c0
    void Prune();                                                             // 0x9359a0
    void Add(const RAiSkirmishResponseBlueprint&);                             // 0x935a00
    void EnemyUnitSighting(const ReconBlip&);                                 // 0x9361e0
    void BaseMassExtractorsFull() { Signal(ESKIRMISHEVENT_BaseMassExtractorsFull); } // 0x936060
    void BaseDestroyed() { Signal(ESKIRMISHEVENT_BaseDestroyed); }              // 0x9360f0
    void BaseUnableToExpand() { Signal(ESKIRMISHEVENT_BaseUnableToExpand); }   // 0x936180
    void UnitCompleted(Unit&);                                                 // 0x935d60
    void UnitDestroyed(Unit&);                                                 // 0x935e70
    void ResearchUnlocked(const std::string&);                                // 0x935f10
    void EnemyDamageTaken(Unit&);                                              // 0x9362f0
    CAiBrain* mBrain=nullptr;                                                 // +0x18
    unsigned mUnknown1C=0,mUnknown20=0;                                       // +0x1c,+0x20
    std::map<int,std::vector<AiSkirmishEvent*>> mEvents;                       // +0x24
    std::vector<std::unique_ptr<AiSkirmishResponse>> mResponses;               // +0x30
    std::vector<AiSkirmishEvent*> mRepeat;                                     // +0x40
    unsigned mNextEvent=0,mPeriod=50,mElapsed=0;                                    // +0x50..+0x58
    // The event index, repeat queue and responses all borrow these events.
    std::vector<std::unique_ptr<AiSkirmishEvent>> mOwnedEvents;
private:
    void Signal(ESkirmishEventType);
};

class AiSkirmishTeamManager {
public:
    struct Target {
        SimArmy* army;
        std::int16_t threat;
        float distance,score;
    };
    struct Alert {
        Alert()=default;
        Alert(unsigned source,const gpg::Vector3& pos,unsigned until,float rank,float amount,unsigned type)
            : army(source),position(pos),expiry(until),priority(rank),magnitude(amount),air(type) {}
        // Original alert copies load the position and both scores through
        // x87. EnemyPick above is copied as four unconverted words.
        Alert(const Alert& other) noexcept { *this=other; }                    // 0x964f40
        Alert& operator=(const Alert& other) noexcept {                        // 0x97a410
            army=other.army;
            position=LoadPosition(other.position);
            expiry=other.expiry;
            priority=gpg::LoadX87(other.priority);
            magnitude=gpg::LoadX87(other.magnitude);
            air=other.air;
            return *this;
        }

        unsigned army;
        gpg::Vector3 position;
        unsigned expiry;
        float priority,magnitude;
        unsigned air;
    };
    void ReportThreat(SimArmy&,const gpg::Vector3&,float,float,unsigned);      // 0x9775b0
    std::vector<Alert> Threats(SimArmy&);                                     // 0x977590
    void PruneThreats(SimArmy&);                                              // 0x977640
    void Initialize(SimArmy&);                                               // 0x976ba0
    void SelectLeader(SimArmy&);                                             // 0x976db0
    void SelectTarget(SimArmy&);                                             // 0x976f10
    CPlatoon* FindMergePlatoon(SimArmy&,const gpg::Vector3&,float radius,const CPlatoon& source,
                                ESkirmishPlatoonTaskType) const;              // 0x977370
    AiSkirmishBase* TeammateNearest(SimArmy&,const gpg::Vector3&) const;       // 0x9774c0
    bool TeammateHasBase(SimArmy&,const gpg::Vector3&) const;                 // 0x977410
    void EnemyDamageTaken(SimArmy&,Unit&) const;                              // 0x9776b0
    std::vector<unsigned> mArmies;                                           // +0x04
    unsigned mLeader=~0u,mTarget=~0u;                                         // +0x10,+0x14
    std::vector<Target> mTargets;                                             // +0x18
    std::vector<Alert> mAlerts;                                               // +0x28
};

struct AiSkirmishDefensivePoint {
    gpg::RType* GetClass() const { return gpg::RTYPE_Of<AiSkirmishDefensivePoint>(); } // 0x95e3a0
    gpg::RRef GetDerivedObjectRef() { return {this,GetClass()}; }             // 0x95e3c0
    AiSkirmishDefensivePoint()=default;                                       // 0x95e750
    explicit AiSkirmishDefensivePoint(gpg::Vector3 pos):mPosition(pos) {}      // 0x95e7b0
    std::map<std::string,int> mDefenses;                                 // +0x04
    gpg::Vector3 mPosition{};                                                 // +0x10
    bool mOccupied=false;                                                      // +0x1c
    std::vector<SkirmishPositionIndex> mPositionSlots;                        // +0x20
    void UnitCompleted(Unit&);                                                 // 0x95e840
    void UnitDestroyed(Unit&);                                                 // 0x95e990
    int Count(Unit&) const;                                                    // 0x95eae0
    int Count(const std::string&) const;                                       // 0x95eb80
};
} // namespace Moho
