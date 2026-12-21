#pragma once
#include "ArmyVariableData.h"
#include "ResearchCommand.h"
#include "STICommand.h"
#include "STIEntityVariable.h"
#include "STISound.h"
#include "STIUnitVariable.h"
#include <vector>

namespace Moho {

struct STIEntityUpdate {
    EntId mId{};
    SSTIEntityVariableData mData;
};
struct STIUnitUpdate {
    EntId mId{};
    SSTIUnitVariableData mData;
    // The producer at 0x67ba58 copies this extra word from an army-indexed table.
    unsigned mUnknown458=0;
};
struct STICommandUpdate {
    int mId=0;
    SSTICommandVariableData mData;
};
struct STIResearchUpdate {
    ResearchCmdId mId;
    SSTIResearchCommandVariableData mData;
};

// 0x61c310. Counts are the number of live elements, independent of capacity.
struct STIVectorCounts {
    unsigned mSounds=0,mArmies=0,mEntities=0,mUnits=0,mCommands=0,mResearch=0;
};

// Counts and Reserve at 0x61c330 and 0x61c3d0 use only the first six
// vectors. Command visibility and ID retirement are independent streams.
struct STISnapshotVectors {
    STISoundRequests mSounds;                                                   // +0x14
    std::vector<SSTIArmyVariableData> mArmies;                                  // +0x34
    std::vector<STIEntityUpdate> mEntities;                                     // +0x64
    std::vector<STIUnitUpdate> mUnits;                                          // +0x74
    std::vector<STICommandUpdate> mCommands;                                    // +0xb4
    std::vector<STIResearchUpdate> mResearch;                                   // +0xf4

    std::vector<SSTICommandConstantData> mNewCommands;                         // +0xa4
    std::vector<int> mHiddenCommandIds;                                        // +0xc4
    std::vector<int> mRemovedCommandIds;                                       // +0xd4

    std::vector<SSTIResearchCommandConstantData> mNewResearch;                 // +0xe4
    std::vector<ResearchCmdId> mHiddenResearchIds;                              // +0x104
    std::vector<ResearchCmdId> mRemovedResearchIds;                             // +0x114

    STIVectorCounts Counts() const;                                            // 0x61c330
    void Reserve(const STIVectorCounts&);                                      // 0x61c3d0
};
} // namespace Moho
