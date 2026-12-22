#pragma once
#include "AiSkirmishSpending.h"
#include "AiSkirmishEvent.h"
#include "AiSkirmishStrategicTask.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishIntel.h"
#include "SimResources.h"
#include <map>

namespace Moho {
enum EAlliance : int;
struct ThreatSample;
class CPlatoon;
class RAiSkirmishEngineerBlueprint;
class AiMarkerUtility;
class STIMap;
class RRuleGameRules;

// In the archive the Lua object and the stage-4 task identify the same
// manager. Keep the native spending interface first for command dispatch.
class AiSkirmishStrategicManager : public AiSkirmishSpending, public CScriptObject,
                                   public AiSkirmishStrategicTask {
public:
    AiSkirmishStrategicManager() : AiSkirmishStrategicTask(*this) {}           // 0x95f550
    AiSkirmishStrategicManager(CAiBrain&,RAiSkirmishArchetypeBlueprint&);
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<AiSkirmishStrategicManager>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    AiSkirmishStrategicManager(CAiBrain&,Sim&,RAiSkirmishArchetypeBlueprint&);
    gpg::Vector3 NearestOccupiedDefense(const gpg::Vector3&) const;             // 0x966650
    ESkirmishTargPref TargetPreference() const { return mTargetPreference; }     // 0x976ad0
    AiSkirmishBase* AddBase(const std::string&,gpg::Vector3,float radius);      // 0x9609d0
    gpg::Vector3 FindDefensePosition(const RAiSkirmishEngineerBlueprint&,gpg::Vector3); // 0x966750
    bool CanPlaceDefense(const RAiSkirmishEngineerBlueprint&);                 // 0x966e50
    void SetArchetype(const std::string&);                                    // 0x9635e0
    float ArmyStructureMass(const gpg::Vector3&,float radius,unsigned armyIndex) const; // 0x965840
    float StructureMass(const gpg::Vector3&,float radius,EAlliance) const;     // 0x965700
    long double UnitCapRatio() const;                                         // 0x9676c0
    IResources::List LocalDeposits(const gpg::Vector3&,float radius) const;     // 0x962b80
    const char* PickStartingBase() const;                                      // 0x963690
    const char* PickExpansionBase() const;                                     // 0x963700
    bool TestFlag(const std::string&) const;                                   // 0x9619a0
    bool StartOccupied(const gpg::Vector3&) const;                             // 0x960cf0
    AiSkirmishBase* NearestActive(const gpg::Vector3&) const;                  // 0x9638c0
    std::vector<gpg::Vector3> ExpansionMarkers() const;                        // 0x9617b0
    void SortExpansionMarkers(std::vector<gpg::Vector3>&,bool weighted,int budget) const; // 0x96dc80,0x96ddf0
    void StartResourceExpansionBase();                                        // 0x961bd0
    void Expand();                                                            // 0x961c00
    void ClearResourceExpansionBase();                                         // 0x962700
    bool HasFreeMassPoint() const;                                            // 0x963310
    AiSkirmishBase* BaseNeedingEngineer() const;                              // 0x963380, 0x9633c0
    AiSkirmishBase* BaseNeedingDefenses() const;                              // 0x963400, 0x9634f0
    bool NeedScouting(unsigned threshold) const;                              // 0x965bb0
    void AssignExtractor(Unit&);                                              // 0x9630b0
    virtual void UnitCompleted(Unit&);                                         // 0x9670d0
    void UnitDestroyed(Unit&);                                                 // 0x9672c0
    unsigned LastSeen(const gpg::Vector3&,unsigned mask) const;                 // 0x960900
    void SurveyThreats();                                                      // 0x961100
    static void SortThreats(std::vector<ThreatSample>&,const gpg::Vector3&,int); // 0x96db20
    void EnemyDamageTaken(Unit&);                                              // 0x79e4cf
    void RecordResearch(const std::string&) override;                           // 0x967610
    void OnUnitVeterancy(Unit&);                                              // 0x967560

    RAiSkirmishArchetypeBlueprint* mArchetype=nullptr;                                 // +0x50
    std::unique_ptr<AiSkirmishEventManager> mEvents;                                            // +0x60
    std::vector<AiSkirmishDefensivePoint*> mDefensivePoints;                    // +0x64
    int mDifficulty=2;                                                        // +0xac
    ESkirmishTargPref mTargetPreference=ESKIRMISHTARGPREF_Strongest;            // +0xb0
    bool mNeedRadar=true;                                                     // +0xb4
    bool mUseAlternateBehaviors=false;                                        // +0xf8
    AiSkirmishTeamManager* mTeam=nullptr;                                     // +0x74, borrowed
    int mStartupTarget=0,mStartupCount=0;                                     // +0xf0, +0xf4
    std::map<std::string,bool> mFlags;                                        // +0x80
    std::vector<AiSkirmishIntelData> mScoutPoints;                            // +0x90
    std::vector<std::unique_ptr<AiSkirmishBase>> mOwnedBases;                 // owner for mBases
    gpg::Vector3 mClearExpansionPosition{};                                   // +0xb8
    unsigned mExpansionCount=0;                                               // +0x8c
    struct AttackTarget {
        gpg::Vector3 position;
        float priority,distance,threat;
    };
    std::vector<AttackTarget> mAttackTargets;                                 // +0xc4
    gpg::Vector3 mAttackOrigin{};                                             // +0xd4
    gpg::Vector3 NavalHuntPosition(gpg::Vector3 from) const;                 // 0x966ec0
    void AttackRoute(CPlatoon&,std::vector<gpg::Vector3>& path);              // 0x9639f0
    void RankTargets(std::vector<AttackTarget>&,int budget);                  // 0x96df50, 0x968150
    std::vector<std::unique_ptr<AiSkirmishDefensivePoint>> mOwnedPoints;
    std::shared_ptr<AiSkirmishTeamManager> mTeamOwner;
    bool mUnknownEC=false;                                                    // +0xec
private:
    void LoadMarkers(const AiMarkerUtility&,const STIMap&);
    void AddResponses(const RRuleGameRules&);
    void SelectTeam(SimArmy&,Sim&);
};
} // namespace Moho

namespace gpg {
template<> inline constexpr std::size_t VectorSlotBytes<Moho::AiSkirmishStrategicManager::AttackTarget> = 24; // 0x96ac80
} // namespace gpg
