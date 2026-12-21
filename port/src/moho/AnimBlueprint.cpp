#include "AnimBlueprint.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "GameRules.h"
#include "RandomStream.h"
#include "SerializedEnum.h"
#include "gpg/RVectorType.h"

namespace Moho {

void RAnimEventsBlueprint::PostLoad(RRawAnimBlueprint* owner) {
    mOwner=owner;
    mOnStart.clear();
    mOnEnd.clear();
    mTimed.clear();
    for (auto& event:mEvents) {
        event.mOwner=this;
        if (event.mTrigger==AETT_OnLoop) event.SetLoopTime();
    }
    for (auto& event:mEvents) {
        if (event.mTrigger==AETT_OnStart) mOnStart.push_back(&event);
        else if (event.mTrigger==AETT_OnEnd) mOnEnd.push_back(&event);
        else mTimed.push_back(&event);
    }
}

gpg::RType* RRawAnimBlueprint::GetClass() const { return gpg::RTYPE_Of<RRawAnimBlueprint>(); }
gpg::RRef RRawAnimBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }
gpg::RType* RAnimPackBlueprint::GetClass() const { return gpg::RTYPE_Of<RAnimPackBlueprint>(); }
gpg::RRef RAnimPackBlueprint::GetDerivedObjectRef() { return {this,GetClass()}; }

void RAnimPackEntry::Resolve(RRuleGameRules& rules) {
    mRawAnim=rules.FindRawAnim(RResId(mRawAnimName.c_str()));                  // 0x556530
}

void RAnimPackBlueprint::PostLoad() {
    mTotalLikelihood=0;
    if (mRawAnimEntries.empty()) return;
    auto& rules=dynamic_cast<RRuleGameRules&>(*mSpec);
    for (auto& entry:mRawAnimEntries) {
        entry.Resolve(rules);
        mTotalLikelihood=int(unsigned(mTotalLikelihood)+unsigned(entry.mLikelihood));
    }
}

unsigned AnimRandomBelow(CMersenneTwister& rng,unsigned bound) {
    return unsigned((std::uint64_t(rng.Next())*bound)>>32);
}

RRawAnimBlueprint* RAnimPackBlueprint::Select(CMersenneTwister* simulationRandom) const {
    if (mRawAnimEntries.empty()) return nullptr;
    if (mRawAnimEntries.size()==1) return mRawAnimEntries.front().mRawAnim;
    // The original reads the simulation stream at +0x924 only for a pack
    // with several entries. No stream also covers an absent simulation.
    if (!simulationRandom) return nullptr;
    int draw=int(AnimRandomBelow(*simulationRandom,unsigned(mTotalLikelihood)+1u));
    unsigned sum=0;
    for (const auto& entry:mRawAnimEntries) {
        sum+=unsigned(entry.mLikelihood);
        if (int(sum)>=draw) return entry.mRawAnim;
    }
    return mRawAnimEntries.front().mRawAnim;
}

namespace {
void RegisterEventEnums() {
    static constexpr gpg::REnumValue triggers[]={
        {AETT_OnStart,"AETT_OnStart"},{AETT_OnFrame,"AETT_OnFrame"},
        {AETT_OnLoop,"AETT_OnLoop"},{AETT_OnEnd,"AETT_OnEnd"}};
    static constexpr gpg::REnumValue directions[]={
        {AED_Forward,"AED_Forward"},{AED_Reverse,"AED_Reverse"},{AED_Both,"AED_Both"}};
    static constexpr gpg::REnumValue commands[]={
        {AECT_PlayEffect,"AECT_PlayEffect"},{AECT_PlaySound,"AECT_PlaySound"},
        {AECT_AnimStateEvent,"AECT_AnimStateEvent"},{AECT_LuaCallback,"AECT_LuaCallback"},{AECT_Offset,"AECT_Offset"}};
    // These types use the enum metadata only. There is no save/load helper.
    static detail::SerializedEnumInfo trigger(typeid(EAnimEventTriggerType),"EAnimEventTriggerType",
        ".?AW4EAnimEventTriggerType@Moho@@","AETT_",triggers,std::size(triggers)); // 0x54f060
    static detail::SerializedEnumInfo direction(typeid(EAnimEventDirection),"EAnimEventDirection",
        ".?AW4EAnimEventDirection@Moho@@","AED_",directions,std::size(directions)); // 0x54f2d0
    static detail::SerializedEnumInfo command(typeid(EAnimEventCommandType),"EAnimEventCommandType",
        ".?AW4EAnimEventCommandType@Moho@@","AECT_",commands,std::size(commands)); // 0x54f4e0
}

void Args(BlueprintType<RAnimEventArgsBlueprint>& type) {                    // 0x54f8e0
    using T=RAnimEventArgsBlueprint;
    type.Field<std::string>("StringArg1",offsetof(T,mStringArg1),
        "string data 1 (currently: sound to play, effect to play, anim state command, lua callback)");
    type.Field<std::string>("StringArg2",offsetof(T,mStringArg2),"string data 2 (currently: transition name)");
    type.Field<int>("IntArg1",offsetof(T,mIntArg1),"integer data 1 (currently: frame number)");
    type.Field<int>("IntArg2",offsetof(T,mIntArg2),"integer data 2 (currently: fx duration)");
    type.Field<gpg::Vector3>("VectorArg1",offsetof(T,mVectorArg1),"vector data 1 (currently: offset)");
}

void Event(BlueprintType<RAnimEventBlueprint>& type) {                         // 0x54fad0
    using T=RAnimEventBlueprint;
    type.Field<EAnimEventTriggerType>("Trigger",offsetof(T,mTrigger),
        "When to trigger this event (OnStart, OnEnd, OnLoop, etc)");
    type.Field<float>("Time",offsetof(T,mTime),"Time in seconds to fire the event on");
    type.Field<EAnimEventCommandType>("Type",offsetof(T,mType),"Type of command to issue (PlayEffect, PlaySound, etc)");
    type.Field<EAnimEventDirection>("Direction",offsetof(T,mDirection),
        "Direction animation may be playing in to fire the event (forward, reverse, both)");
    type.Field<RAnimEventArgsBlueprint>("Args",offsetof(T,mArgs),
        "Arguments to use when firing the event, which values are used dependant on mCommand");
}

void Events(BlueprintType<RAnimEventsBlueprint>& type) {                       // 0x54fc50
    type.Field<std::vector<RAnimEventBlueprint>>("Events",offsetof(RAnimEventsBlueprint,mEvents),"List of events");
}

void PackEntry(BlueprintType<RAnimPackEntry>& type) {                          // 0x5507e0
    type.Field<std::string>("RawAnimName",offsetof(RAnimPackEntry,mRawAnimName),"Name of RawAnim blueprint for this entry");
    type.Field<int>("Likelihood",offsetof(RAnimPackEntry,mLikelihood),
        "Weighted probability to use when determining which raw anim to choose");
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void RawAnim(BlueprintType<RRawAnimBlueprint>& type) {                         // 0x5503a0, 0x550480
    using T=RRawAnimBlueprint;
    type.Base<RBlueprint>();
    type.Field<std::string>("ScaName",offsetof(T,mScaName),"Name of .sca file for the animation");
    type.Field<RAnimEventsBlueprint>("Events",offsetof(T,mEvents),"Collection of events associated with this .sca file");
    type.Field<float>("PlaybackSpeed",offsetof(T,mPlaybackSpeed),"Playback speed we use with this SCA");
    type.Field<float>("BlendInTime",offsetof(T,mBlendInTime),
        "Blend in time for this animation (cross-fades with previous animation)");
}

void AnimPack(BlueprintType<RAnimPackBlueprint>& type) {                       // 0x550c50
    type.Base<RBlueprint>();
    type.Field<std::vector<RAnimPackEntry>>("RawAnimEntries",offsetof(RAnimPackBlueprint,mRawAnimEntries),
        "List of RawAnims and data associated per sca per animPack (percent change to play, etc...)");
}
#pragma clang diagnostic pop

// An events collection is serialized as an alias into its owning raw
// animation. The catalog supplies the animation itself when loading.
void SaveEvents(gpg::WriteArchive* a,void* p,int,gpg::RRef*,gpg::SerSaveConstructResult* result) { // 0x550040
    auto& events=*static_cast<RAnimEventsBlueprint*>(p);
    gpg::RRef owner{};
    a->WritePointer(gpg::REF_MakeDynamic(events.mOwner),gpg::kTrackUnowned,&owner);
    result->mState=gpg::kTrackOwned;
    result->mSaveFields=false;
}

void LoadEvents(gpg::ReadArchive* a,int,gpg::RRef*,gpg::SerConstructResult* result) { // 0x550120
    gpg::RRef owner{};
    auto* info=a->ReadPointer(&owner);                                         // 0x555970
    auto ref=gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<RRawAnimBlueprint>());
    if (!ref.mObj) throw std::runtime_error("missing animation for event collection");
    auto& raw=*static_cast<RRawAnimBlueprint*>(ref.mObj);
    result->SetOwned(gpg::REF_Make(&raw.mEvents),1);
}
} // namespace

void ANIM_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    BOUNDS_RegisterReflection();
    RegisterEventEnums();
    static BlueprintType<RAnimEventArgsBlueprint> args("RAnimEventArgsBlueprint",
        ".?AURAnimEventArgsBlueprint@Moho@@",Args);
    static BlueprintType<RAnimEventBlueprint> event("RAnimEventBlueprint",".?AVRAnimEventBlueprint@Moho@@",Event);
    static BlueprintType<RAnimEventsBlueprint> events("RAnimEventsBlueprint",".?AVRAnimEventsBlueprint@Moho@@",Events);
    static gpg::SerSaveConstructHelper<RAnimEventsBlueprint> save(SaveEvents);
    static gpg::SerConstructHelper<RAnimEventsBlueprint> load(LoadEvents,[](void* p) {
        delete static_cast<RAnimEventsBlueprint*>(p);
    });
    static BlueprintType<RRawAnimBlueprint> raw("RRawAnimBlueprint",".?AVRRawAnimBlueprint@Moho@@",RawAnim);
    RegisterBlueprintArchive<RRawAnimBlueprint,&RRuleGameRules::FindRawAnim>();
    static BlueprintType<RAnimPackEntry> entry("RAnimPackEntry",".?AURAnimPackEntry@Moho@@",PackEntry);
    static BlueprintType<RAnimPackBlueprint> pack("RAnimPackBlueprint",".?AVRAnimPackBlueprint@Moho@@",AnimPack);
    RegisterBlueprintArchive<RAnimPackBlueprint,&RRuleGameRules::FindAnimPack>();
    gpg::RTYPE_RegisterVector<RAnimEventBlueprint>(
        ".?AV?$vector@VRAnimEventBlueprint@Moho@@V?$allocator@VRAnimEventBlueprint@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RAnimPackEntry>(
        ".?AV?$vector@URAnimPackEntry@Moho@@V?$allocator@URAnimPackEntry@Moho@@@std@@@std@@");
}

} // namespace Moho
