#pragma once
#include "SkirmishPositions.h"
#include "CommandUnits.h"
#include "AiSkirmishItem.h"
#include "SimResources.h"
#include "AiSkirmishResourceManager.h"
#include "Task.h"
#include <memory>
#include <map>
#include <string>

namespace Moho {
class CAiBrain;
class CPlatoon;
class RAiSkirmishBaseBlueprint;
class RRuleGameRules;

class AiSkirmishManager : public CTask {
public:
    AiSkirmishManager() : CTask(nullptr) {}                                   // 0x94d4c0
    void Start(CAiBrain&,const std::string& name);                             // 0x94d420
    void SetEnabled(bool value) { mEnabled=value; }                           // 0x94d550
    void SetPeriod(unsigned period) { mPeriod=period; }                         // 0x94d640
    int Execute() override;                                                   // 0x94d560
    virtual void OnSweep() {}                                                 // 0x94d2b0
    void Append(AiSkirmishItem&);                                            // 0x94d650
    AiSkirmishItem* Pick() const;                                              // 0x94d6c0
    AiSkirmishItem* Pick(Unit&) const;                                        // 0x94e030, 0x94eaa0
    void Wait(Unit&);                                                        // 0x94d9c0
    CPlatoon& StartSupport(Unit&);
    bool Contains(Unit&) const;                                               // 0x94dec0, 0x94ea80
    CAiBrain* mBrain=nullptr;                                                 // +0x18
    CommandUnits mUnits;                                                      // +0x58
    // Sorting changes the iteration order without moving the items. The
    // manager owns its template and archive entries. Callers can also append
    // a borrowed item whose lifetime spans the manager's use of it.
    std::vector<AiSkirmishItem*> mItems;                                     // +0x1c
    std::vector<std::unique_ptr<AiSkirmishItem>> mOwnedItems;
    bool mEnabled=true,mSort=true,mUnknown2e=false;                            // +0x2c..2e
    unsigned mPeriod=50,mNext=0;                                              // +0x30,+0x34
    std::string mBaseName;                                                   // +0x38
};

class AiEngineerSkirmishManager : public AiSkirmishManager {
public:
    void OnSweep() override {}                                                // 0x94e4d0
    void Add(Unit&);                                                          // 0x94dee0
    void Assign(Unit&);                                                       // 0x94e200
    bool IsEngineer(Unit&) const;                                              // 0x94dda0
    int mCount=0;                                                             // +0x80
};
class AiFactorySkirmishManager : public AiSkirmishManager {
public:
    void Add(Unit&);                                                          // 0x94ed40
    void Assign(Unit&);                                                       // 0x94ed60
    void HalfBakeExperimental();                                              // 0x94f000
    void CheckFactories();                                                    // 0x94ec70
    bool IsFactory(Unit&) const;                                               // 0x94e780
};

class AiFormSkirmishManager : public AiSkirmishManager {
public:
    void OnSweep() override;                                                  // 0x94f4d0
    float mUnknown54=50;                                                      // +0x54
    gpg::Vector3 mUnknown58{};                                               // +0x58
};

// Individually owned managers can be restored through either the base or
// the task stage first, without moving a scheduled task. Unit links
// back to the owning base and manager entries are all borrowed.
struct AiSkirmishBaseState {
    RRuleGameRules& Rules() const;
    unsigned OverlappingPoints(Unit&) const;

    CAiBrain* mBrain=nullptr;                                                 // +0x34
    std::unique_ptr<AiFactorySkirmishManager> mFactories=std::make_unique<AiFactorySkirmishManager>(); // +0x38
    std::unique_ptr<AiEngineerSkirmishManager> mEngineers=std::make_unique<AiEngineerSkirmishManager>(); // +0x3c
    std::unique_ptr<AiFormSkirmishManager> mFormations=std::make_unique<AiFormSkirmishManager>(); // +0x40
    std::unique_ptr<AiSkirmishResourceManager> mBudget;                        // +0x44
    std::string mName;                                                        // +0x4c
    float mMassTarget=0;                                                      // +0x70
    std::map<std::string,int> mUnitCounts;                                    // +0x74
    IResources::List mMassPoints;                                             // +0x80
    unsigned mMassBuilt=0,mMassAllied=0;                                     // +0x90, +0x94
    int mEngineerCount=0,mEngineerLimit=0;                                    // +0x98, +0x9c
    float mRadius=0;                                                          // +0xac
    bool mNeedEngineer=false;                                                 // +0xb0
    bool mActive=false,mNaval=false;                                          // +0x68,+0x69
    std::vector<SkirmishPositionIndex> mPositionSlots;                        // +0xb4
    RAiSkirmishBaseBlueprint* mBlueprint=nullptr;                             // +0x48, borrowed
};
} // namespace Moho
