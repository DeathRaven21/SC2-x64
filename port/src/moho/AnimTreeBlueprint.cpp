#include "AnimTreeBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include "SerializedEnum.h"
#include "gpg/RVectorType.h"

namespace Moho {

gpg::RType* RAnimTreeBlueprint::GetClass() const { return gpg::RTYPE_Of<RAnimTreeBlueprint>(); }
gpg::RRef RAnimTreeBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }

namespace {
void NodeData(BlueprintType<RAnimTreeBlueprintNodeData>& type) {               // 0x5566e0
    using T=RAnimTreeBlueprintNodeData;
    type.Field<bool>("Looping",offsetof(T,mLooping),"Flags animation as looping");
    type.Field<bool>("ScaleByMovementSpeed",offsetof(T,mScaleByMovementSpeed),
        "Flags animation as being scaled by unit movement speed");
    type.Field<bool>("PlaybackWithMovementDir",offsetof(T,mPlaybackWithMovementDir),
        "Flags animation as playing forward when moving forward, and backwards when moving backwards");
    type.Field<int>("StartAtFrame",offsetof(T,mStartAtFrame),"Frame offset to start playing animation back at");
    type.Field<bool>("RandomStartFrame",offsetof(T,mRandomStartFrame),"Start at a random frame offset");
}

void Transition(BlueprintType<RAnimTreeBlueprintTransitions>& type) {          // 0x5567f0
    using T=RAnimTreeBlueprintTransitions;
    type.Field<std::string>("EventName",offsetof(T,mEventName),"Event name");
    type.Field<int>("TargetStateID",offsetof(T,mTargetStateID),"State to transition to");
}

void State(BlueprintType<RAnimTreeBlueprintState>& type) {                    // 0x556ad0
    using T=RAnimTreeBlueprintState;
    type.Field<std::string>("StateName",offsetof(T,mStateName),"Name of this state");
    type.Field<int>("StateID",offsetof(T,mStateID),"Number value representing this state's ID");
    type.Field<int>("ParentID",offsetof(T,mParentID),"Number value representing the parent state's ID, -1 for no parent");
    type.Field<std::vector<RAnimTreeBlueprintTransitions>>("Transitions",offsetof(T,mTransitions),
        "Set of transitions for this state");
    type.Field<EAnimNodeTypes>("NodeType",offsetof(T,mNodeType),"Type of this node");
    type.Field<RAnimTreeBlueprintNodeData>("NodeData",offsetof(T,mNodeData),"Data associated with this node");
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void Tree(BlueprintType<RAnimTreeBlueprint>& type) {                          // 0x556cd0
    using T=RAnimTreeBlueprint;
    type.Base<RBlueprint>();
    type.Field<std::vector<RAnimTreeBlueprintState>>("AnimTreeStates",offsetof(T,mAnimTreeStates),
        "Flat list of states in this tree");
    type.Field<int>("StartStateID",offsetof(T,mStartStateID),"Start state for this anim tree");
}
#pragma clang diagnostic pop
} // namespace

void ANIMTREE_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    static BlueprintType<RAnimTreeBlueprintNodeData> data("RAnimTreeBlueprintNodeData",
        ".?AVRAnimTreeBlueprintNodeData@Moho@@",NodeData);
    static BlueprintType<RAnimTreeBlueprintTransitions> transition("RAnimTreeBlueprintTransitions",
        ".?AVRAnimTreeBlueprintTransitions@Moho@@",Transition);
    static BlueprintType<RAnimTreeBlueprintState> state("RAnimTreeBlueprintState",
        ".?AVRAnimTreeBlueprintState@Moho@@",State);
    static BlueprintType<RAnimTreeBlueprint> tree("RAnimTreeBlueprint",".?AVRAnimTreeBlueprint@Moho@@",Tree);
    RegisterBlueprintArchive<RAnimTreeBlueprint,&RRuleGameRules::FindAnimTree>();
    gpg::RTYPE_RegisterVector<RAnimTreeBlueprintTransitions>(
        ".?AV?$vector@VRAnimTreeBlueprintTransitions@Moho@@V?$allocator@VRAnimTreeBlueprintTransitions@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RAnimTreeBlueprintState>(
        ".?AV?$vector@VRAnimTreeBlueprintState@Moho@@V?$allocator@VRAnimTreeBlueprintState@Moho@@@std@@@std@@");
    static constexpr gpg::REnumValue tokens[]={
        {EANT_BasicAnim,"EANT_BasicAnim"},{EANT_Messenger,"EANT_Messenger"},{EANT_Linkup,"EANT_Linkup"}};
    static detail::SerializedEnumInfo node(typeid(EAnimNodeTypes),"EAnimNodeTypes",
        ".?AW4EAnimNodeTypes@Moho@@","EANT_",tokens,std::size(tokens));         // 0x71bf20
}
} // namespace Moho
