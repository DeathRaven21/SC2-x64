#pragma once
#include "Blueprint.h"
#include "SkirmishVectors.h"
#include <memory>

namespace Moho {
class RAiSkirmishEngineerBlueprint;
class RAiSkirmishFactoryBlueprint;
class RAiSkirmishFormBlueprint;

class RAiSkirmishItemBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x57ba50
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    virtual RAiSkirmishItemBlueprint* AsItem() { return this; }                // 0x57b400
    virtual RAiSkirmishEngineerBlueprint* AsEngineer() { return nullptr; }      // 0x57b410
    virtual RAiSkirmishFactoryBlueprint* AsFactory() { return nullptr; }        // 0x57b420
    virtual RAiSkirmishFormBlueprint* AsForm() { return nullptr; }              // 0x57b430
    void ParseConditions(RRuleGameRules&);                                    // 0x57bbb0

    int mBasePriority=-1;
    bool mAnnounceItem=false,mAnnounceFail=false,mDebugItem=false;
    ESkirmishResourceType mSkirmishResourceType=ESKIRMISHRES_Slush;
    int mInstanceCount=-1,mMaxInstanceCount=-1,mMinDifficultyLevel=0;
    std::string mSharedInstanceCount;
    std::vector<std::string> mItemGroups;
    SkirmishConditions mConditions;
};

class RAiSkirmishEngineerBlueprint : public RAiSkirmishItemBlueprint {
public:
    using RAiSkirmishItemBlueprint::RAiSkirmishItemBlueprint;                  // 0x57c2b0
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    RAiSkirmishEngineerBlueprint* AsEngineer() override { return this; }       // 0x57b4a0

    ESkirmishPlatoonTaskType mPlatoonBehavior=ESKIRMISHPLATOONTASK_EngineerBuild;
    std::vector<std::string> mBuilderIds;
    std::string mUnitToBuild;
    bool mStartupItem=false;
    ESkirmishBuildLocationType mBuildLocation=SKIRMISHBUILDLOC_Engineer;
    ESkirmishBuildRelativeType mBuildRelative=SKIRMISHBUILDREL_Closest;
    ESkirmishThreatCheckType mThreatCheckType=ESKIRMISHTHREATCHECKTYPE_Destination;
    int mNumJumps=25,mJumpSize=3,mBufferSize=2;
    EThreatType mThreatType=THREATTYPE_Overall;
    int mNumThreatRings=-1,mThreatMinimum=-10000,mThreatMaximum=10000;
    std::string mCategoryCheck;
    float mCategoryCheckRadius=-1;
    int mCategoryCheckMinimum=-1,mCategoryCheckMaximum=-1;
    EAlliance mAlliance=EAlliance(3);
    std::vector<std::string> mUnitIds;
    int mUnitIdsMaximumCount=0,mUnitIdsMinimumCount=0;
    float mUnitBuildDistanceMaximum=-1;
};

class RAiSkirmishFactoryBlueprint : public RAiSkirmishItemBlueprint {
public:
    using RAiSkirmishItemBlueprint::RAiSkirmishItemBlueprint;                  // 0x57cbd0
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    RAiSkirmishFactoryBlueprint* AsFactory() override { return this; }         // 0x57b510

    std::string mFactoryType;
    SkirmishFactoryPlatoons mPlatoons;
};

class RAiSkirmishFormBlueprint : public RAiSkirmishItemBlueprint {
public:
    using RAiSkirmishItemBlueprint::RAiSkirmishItemBlueprint;                  // 0x57d0f0
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    RAiSkirmishFormBlueprint* AsForm() override { return this; }               // 0x57b580

    std::string mPlatoonTemplate;
    ESkirmishPlatoonTaskType mPlatoonBehavior=ESkirmishPlatoonTaskType(38);
    ESkirmishPlatoonTaskType mAlternatePlatoonBehavior=ESkirmishPlatoonTaskType(38);
};

class RAiSkirmishResponseBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x57d9f0
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    void LoadResponseData(const LuaObject& table);                            // 0x57db90
    void CopyResponseData(LuaObject& target) const;                           // 0x57dc70

    bool mAnnounceResponse=false;
    ESkirmishResponseType mResponseType=ESKIRMISHRESPONSE_ChangeSpending;
    ESkirmishResponseScope mResponseScope=ESKIRMISHRESPONSESCOPE_Strategic;
    int mResponseCountMaximum=-1;
    std::vector<RAiSkirmishEventBlueprint> mEvents;
    std::vector<std::string> mResponseGroups;
    std::unique_ptr<LuaObject> mResponseData=std::make_unique<LuaObject>();
};

class RAiSkirmishBaseBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x57e1a0
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    bool mListItems=false;
    int mMaxEngineers=2;
    float mMinMassPercentFull=.5f;
    std::vector<std::string> mBaseItemGroups;
};

class RAiSkirmishArchetypeBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x57ec00
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    std::vector<std::string> mStartingBases,mExpansionBases,mArchetypeResponseGroups;
    std::vector<RArchetypeResearchPlan> mResearchPlans;
    std::vector<RArchetypeEconomyItem> mEconomyPlan;
    std::vector<RArchetypeNeuralPlatoonItem> mPlatoonPlan;
    bool mUseStartEngineerItems=false;
    float mExpansionRange=450;
};

void SKIRMISH_RegisterReflection();
} // namespace Moho
