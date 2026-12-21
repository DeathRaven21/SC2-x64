#pragma once
#include "Blueprint.h"
#include <vector>

namespace Moho {

enum EAnimNodeTypes : int { EANT_BasicAnim=0,EANT_Messenger=1,EANT_Linkup=2 };

class RAnimTreeBlueprintNodeData {                                           // 0x556590
public:
    bool mLooping=false;
    bool mScaleByMovementSpeed=false;
    bool mPlaybackWithMovementDir=false;
    bool mRandomStartFrame=false;
    int mStartAtFrame=0;
};

class RAnimTreeBlueprintTransitions {                                        // 0x556760
public:
    std::string mEventName;
    int mTargetStateID=-1;
};

class RAnimTreeBlueprintState {                                              // 0x556930
public:
    std::string mStateName;
    int mStateID=-1,mParentID=-1;
    std::vector<RAnimTreeBlueprintTransitions> mTransitions;
    // The x86 constructor leaves this slot untouched until the blueprint
    // supplies it. Use a defined value for an incomplete input record.
    EAnimNodeTypes mNodeType=EANT_BasicAnim;
    RAnimTreeBlueprintNodeData mNodeData;
};

class RAnimTreeBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                              // 0x556b50
    gpg::RType* GetClass() const override;                                     // 0x55b190
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x55b150
    void PostLoad() override {}                                               // 0x556c60

    std::vector<RAnimTreeBlueprintState> mAnimTreeStates;
    int mStartStateID=-1;
};

void ANIMTREE_RegisterReflection();

} // namespace Moho
