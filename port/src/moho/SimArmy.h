#pragma once
#include "ArmyVariableData.h"
#include "ArmyResearch.h"
#include "EntitySet.h"
#include "Platoon.h"
#include <cstring>
#include <vector>

namespace Moho {
class CAiBrain;
enum ESkirmishPlatoonTaskType : int;
class PlatoonTaskFactory;
class CArmyStats;
class CResearchQueue;
class IResearchDispatch;
class Sim;
class CEconomy;
class IAiReconDB;
class CInfluenceMap;
struct SArmyCommand;

// The SimArmy vtable at 0x137c734 is abstract. Its IArmy base begins at
// x86 +8. Returned objects are borrowed for the lifetime of the simulation.
class SimArmy : public IArmy {
public:
    virtual ~SimArmy()=default;
    virtual Sim* GetSim() const=0;                                            // +0x04
    virtual CAiBrain* GetBrain() const=0;                                     // +0x1c
    virtual CEconomy* GetEconomy() { return nullptr; }                         // +0x24
    virtual CArmyStats* GetStats()=0;                                         // +0x54

    void Tick();                                                              // +0x48, 0x80e520
    void SetAlliance(unsigned index,EAlliance);                                // 0x80b8e0
    void AddBuildRestriction(const EntityCategory&);                           // +0xc0, 0x80bb60
    void RemoveBuildRestriction(const EntityCategory&);                        // +0xc4, 0x80bbc0
    void RestrictAvailableUnits(const EntityCategory& category) {              // +0xc8, 0x80bb40
        mVariable.mCategories[0]-=category;
    }
    void UpdateFocus(unsigned);                                               // 0x80b880
    const char* GetPersonality() const { return mVariable.mPersonality.c_str(); } // +0x0c, 0x80b650
    bool IsHuman() const { return !_stricmp(GetPersonality(),"Human"); }        // +0x08, 0x80e440
    float UnitCap() const { return mUnitCap; }                                 // +0xa8, 0x80b750
    void SetUnitCap(float cap) { mUnitCap=cap; }                              // +0xac, 0x80b760
    bool IgnoreUnitCap() const { return mIgnoreUnitCap; }                      // +0xb0, 0x80b780
    void SetIgnoreUnitCap(bool ignore) { mIgnoreUnitCap=ignore; }             // +0xb4, 0x80b790
    float UnitCapUsed() const;                                               // +0x58, 0x80b7b0

    void SetStartPosition(const Vector2f&);                                     // +0x2c, 0x80b6f0
    Vector2f GetStartPosition() const;                                          // +0x30, 0x80b710
    IAiReconDB* GetRecon() const { return mRecon; }                            // +0x20, 0x80b6d0
    bool Flag194() const { return mVariable.mUnknown10C; }                       // +0xbc, 0x80b870
    int GetNoRushTicks() const { return mVariable.mUnknown16C; }                 // +0x1f4
    int CountUnitsInBox(const gpg::Vector3& low,const gpg::Vector3& high,
                        const CommandUnits&) const;                          // +0x8c, 0x80f510
    std::vector<SimArmy*> GetAllies() const;                                  // +0xa4, 0x80ba20
    void WritePlatoonStats(Unit&);                                            // +0x90, 0x80f580
    void UnitAdded(Unit&);                                                  // +0x94, 0x80f8c0
    void UnitRemoved(Unit&);                                                // +0x98, 0x80f930
    void RestoreUnitLinks(Unit&);
    UnitSet CollectUnits() const;                                              // +0x9c, 0x80f970
    void AddAbility(const std::string& slot,const LuaObject& settings);         // 0x810af0
    ArmyAbilityInfo* FindAbilitySlot(const std::string& slot);                  // 0x810d40
    void ActivateAbility(const SArmyCommand&);                                 // 0x810e00
    UnitSet CollectUnits(const EntityCategory&) const;                           // +0xa0, 0x80fa20

    std::vector<CPlatoon*> GetPlatoons() const;                               // +0x5c, 0x80b830
    CPlatoon* MakePlatoon(const char* pattern,const char* ai);                // +0x60, 0x80edf0
    void Disband(const char* uniqueName);                                      // +0x70, 0x80f0a0
    void CullPlatoons();                                                     // 0x80f2e0
    void Disband(CPlatoon&);                                                  // +0x74, 0x80efd0
    CPlatoon* FindMergePlatoon(const gpg::Vector3&,float radius,const CPlatoon& source,
                                ESkirmishPlatoonTaskType) const;              // +0x6c, 0x80ef10
    CPlatoon* FindPlatoon(const char* uniqueName) const;                       // +0x64, 0x80ee50
    CPlatoon* FindPlatoon(Unit&,ESquadClass&) const;                          // +0x68, 0x80eec0
    void AssignToPlatoon(const UnitSet&,const char* uniqueName);              // +0x78, 0x80f190
    void RemoveFromPlatoon(Unit&);                                           // +0x7c, 0x80f1d0
    void RemoveFromPlatoon(const UnitSet&);                                  // +0x80, 0x80f200
    int CountPlatoonsWithTemplate(const char*) const;                         // +0x84, 0x80f240
    int CountPlatoonsWithAI(const char*) const;                               // +0x88, 0x80f290

    // CArmyImpl owns a contiguous run of sets indexed by blueprint ordinal.
    // Their entity pointers are borrowed from the live simulation.
    std::vector<UnitSet> mUnitSets;                                             // +0x2f0
    unsigned mFirstUnitOrdinal=0,mLastUnitOrdinal=0;                            // +0x300,+0x304
    IAiReconDB* mRecon=nullptr;                                               // +0x270, borrowed
    std::vector<CPlatoon*> mPlatoons;                                         // +0x2c0
    PlatoonTaskFactory* mPlanFactory=nullptr;                                  // borrowed
private:
    friend class CArmyImpl;
    std::vector<std::unique_ptr<CPlatoon>> mPlatoonOwners;
    float mUnitCap=0;                                                        // +0x308
    bool mIgnoreUnitCap=false;                                               // +0x30c
    void DestroyPlatoon(CPlatoon&);
    void RemovePlatoon(CPlatoon&,CPlatoon* pool);
public:
    CResearchQueue* mResearchQueue=nullptr;                                    // +0x278, borrowed
    ResearchDefinitions mResearch;                                             // +0x280
    ResearchChanges mResearchSync;                                             // +0x28c
    IResearchDispatch* mResearchDispatch=nullptr;                              // +0x27c, borrowed
    IResearchDispatch* GetResearchDispatch() const { return mResearchDispatch; } // 0x80bcc0
    void LoadResearchDefinitions();                                            // part of army construction
    bool HasResearchedTechnology(const std::string&) const;                     // 0x80fb80
    void ApplyResearch(const std::string&,const EntityCategory&,unsigned level,
                       unsigned modifier) const;                               // 0x80fc10
    void ApplyAllResearchToUnit(Unit*) const;                                  // 0x80fd10
    void SwapResearchChanges(ResearchChanges& out) { mResearchSync.swap(out); } // 0x80ffe0
    ResearchDefinitions& GetResearchDefinitions() { return mResearch; }         // 0x80bcd0
    ResearchDef* FindResearch(unsigned id);                                     // 0x810000
    unsigned ResearchId(const std::string&) const;                              // 0x810040
    bool ResearchFlag(unsigned id,unsigned mask) const;                         // 0x810120
    void SetResearchFlag(unsigned id,unsigned mask,bool enable,unsigned value);  // 0x810160
    void CompleteResearch(unsigned id,CAiBrain&);                               // 0x64b9c0
    void UnlockAllResearch();                                                  // 0x810210
    void UnlockAllUnitsNoResearch();                                           // 0x810340
    CInfluenceMap* mInfluenceMap=nullptr;                                     // +0x2b8, borrowed
    CInfluenceMap* GetInfluenceMap() const { return mInfluenceMap; }           // +0x18, 0x80b6b0
    // The +0x14 value is passed directly to OnCreateAI or OnCreateHuman.
    virtual const char* GetCreateArgument() const { return nullptr; }
    void SyncResearch() const;                                                 // 0x810650
private:
    void FinishResearch(unsigned id,CAiBrain*);
};

void WriteUnitAIStats(Unit&);                                                 // 0x79c130
} // namespace Moho
