#pragma once
#include "EntityCategory.h"
#include "SimulationEnums.h"
#include "SkirmishEnums.h"
#include "gpg/RType.h"
#include <vector>

namespace Moho {

// 0x57b6b0. The parsed sets are part of the archive but only their input
// expressions are reflected. Unnamed enum values are the original sentinels.
class RAiSkirmishCondition : public gpg::RObject {
public:
    gpg::RType* GetClass() const override;                                    // 0x57b360
    gpg::RRef GetDerivedObjectRef() override;                                 // 0x57b380
    ESkirmishConditionType mConditionType=ESkirmishConditionType(68);
    std::string mConditionStringOne,mConditionStringTwo;
    int mConditionIntegerOne=-1,mConditionIntegerTwo=-1;
    float mConditionFloat=0;
    bool mConditionBool=false;
    std::string mConditionCategoryStringOne;
    EntityCategory mConditionCategoryOne;
    std::string mConditionCategoryStringTwo;
    EntityCategory mConditionCategoryTwo;
};

struct RSkirmishFactoryPlatoon {                                              // 0x57ca40
    std::string mUnitId;
    int mNumToBuild=-1;
};

struct RAiSkirmishEventBlueprint {                                            // 0x57d640
    ESkirmishEventType mEventType=ESKIRMISHEVENT_UnitConstructed;
    ESKirmishEventRepeatType mRepeatType=ESKIRMISHEVENTREPEAT_Callback;
    std::string mCategoryString;
    std::vector<std::string> mEventStrings;
    int mNumRings=-1,mThreatValue=0;
    EThreatType mThreatType=EThreatType(11);
    EAlliance mAlliance=EAlliance(3);
    std::string mResType;
    int mMinimum=-1,mMaximum=-1;
};

struct RArchetypeResearchPlan {                                              // 0x57e6f0
    std::vector<std::string> mResearchItems;
    int mUnknown10=0; // initialized separately, not registered as a field
    int mNavalResearchPriority=1,mACUResearchPriority=1,mLandResearchPriority=1;
    int mStructureResearchPriority=1,mAirResearchPriority=1;
};

struct RArchetypeEconomyItem {                                               // 0x57e8a0
    ESkirmishResourceType mResourceType=ESKIRMISHRES_All;
    float mMassCap=0,mMassPercent=-1,mEnergyCap=0,mEnergyPercent=-1;
};

struct RArchetypeNeuralPlatoonItem {                                         // 0x57ea80
    ESkirmishPlatoonTaskType mPlatoonTaskType=ESkirmishPlatoonTaskType(38);
    float mAggressiveness=1;
};

void SKIRMISH_RegisterTypes();
} // namespace Moho
