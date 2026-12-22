#pragma once
#include "ArmyAbilityInfo.h"
#include "ArmyConstantData.h"
#include "Economy.h"
#include "EntityCategory.h"
#include "SimulationEnums.h"
#include "MathReflect.h"
#include "gpg/managed_fastvector.h"

namespace Moho {

// The offsets on unlabelled data refer to the 32-bit structure. Default
// values come from 0x81dc10. Caller 0x80c040 fills colors, AI and faction.
struct SSTIArmyVariableData {
    SSTIArmyVariableData()=default;
    SSTIArmyVariableData(const SSTIArmyVariableData&);                          // 0x6203e0
    SSTIArmyVariableData& operator=(const SSTIArmyVariableData&);              // 0x80ec20

    SEconTotals mEconomy;
    bool mUnknown54=false;
    BVIntSet mSets[3];                                                         // +0x58
    bool mUnknownB8=true;
    BVIntSet mSetC0;
    unsigned mPlayerColor=0,mPlayerColor2=0,mArmyColor=0;                     // +0xe0
    std::string mPersonality="None";                                           // +0xec
    int mFaction=0;
    bool mUnknown10C=false,mUnknown10D=false,mUnknown10E=false,mUnknown10F=true;
    EntityCategory mCategories[2];                                             // +0x110
    bool mUnknown160=false;
    Vector2f mPoint164{};
    int mUnknown16C=0;
    float mUnknown170=100.f;
    Vector2f mPoint174{};
    float mValues17C[4]{1.f,0,0,0};
    gpg::managed_fastvector_n<ArmyAbilityInfo,1> mAbilities;                    // +0x190
};

// The original interface holds the constant and variable snapshots inline.
// Its type installs two archive callbacks and no reflected fields or bases.
class IArmy {
public:
    // This tests only the explicit ally set, including for one's own army.
    bool IsAlly(unsigned index) const {                                       // 0x65f3f0
        return index!=~0u && mVariable.mSets[ALLIANCE_Ally].Contains(index);
    }
    bool IsEnemy(unsigned index) const {                                      // 0x6a0710
        return index!=~0u && mVariable.mSets[ALLIANCE_Enemy].Contains(index);
    }
    bool IsNeutral(unsigned index) const {                                    // 0x821770
        return index==~0u || mVariable.mSets[ALLIANCE_Neutral].Contains(index);
    }
    EAlliance AllianceTo(const IArmy*) const;                                  // 0x63d3f0
    SSTIArmyConstantData mConstant;                                             // +0
    SSTIArmyVariableData mVariable;                                             // +0x80
};
void ARMY_RegisterReflection();

} // namespace Moho
