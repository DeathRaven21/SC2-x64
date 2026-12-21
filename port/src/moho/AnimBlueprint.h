#pragma once
#include "Blueprint.h"
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
class CMersenneTwister;
class RRuleGameRules;
class RRawAnimBlueprint;
class RAnimEventsBlueprint;

enum EAnimEventTriggerType : int { AETT_OnStart=0,AETT_OnFrame=1,AETT_OnLoop=2,AETT_OnEnd=3 };
enum EAnimEventDirection : int { AED_Forward=0,AED_Reverse=1,AED_Both=2 };
enum EAnimEventCommandType : int {
    AECT_PlayEffect=0,AECT_PlaySound=1,AECT_AnimStateEvent=2,AECT_LuaCallback=3,AECT_Offset=4
};

struct RAnimEventArgsBlueprint {                                              // 0x54f960
    std::string mStringArg1,mStringArg2;
    int mIntArg1=-1,mIntArg2=-1;
    gpg::Vector3 mVectorArg1{};
};

class RAnimEventBlueprint {                                                   // 0x54fb30
public:
    EAnimEventTriggerType mTrigger=EAnimEventTriggerType(-1);
    float mTime=-1;
    EAnimEventCommandType mType=EAnimEventCommandType(-1);
    EAnimEventDirection mDirection=AED_Forward;
    RAnimEventArgsBlueprint mArgs;
    RAnimEventsBlueprint* mOwner=nullptr;

    void SetLoopTime() { mTime=mDirection==AED_Reverse ? 0.f : -2.f; }         // 0x54fbd0
};

class RAnimEventsBlueprint {                                                  // 0x54fd50
public:
    RAnimEventsBlueprint()=default;
    RAnimEventsBlueprint(const RAnimEventsBlueprint&)=delete;
    RAnimEventsBlueprint& operator=(const RAnimEventsBlueprint&)=delete;
    void PostLoad(RRawAnimBlueprint* owner);                                  // 0x54fdb0

    std::vector<RAnimEventBlueprint> mEvents;
    // Pointers into mEvents. Rebuild after changing the event array.
    std::vector<RAnimEventBlueprint*> mOnStart,mTimed,mOnEnd;
    RRawAnimBlueprint* mOwner=nullptr;
};

class RRawAnimBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                              // 0x550190
    gpg::RType* GetClass() const override;                                     // 0x54efa0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x54efc0
    void PostLoad() override { mEvents.PostLoad(this); }                      // 0x550330

    std::string mScaName;
    RAnimEventsBlueprint mEvents;
    float mPlaybackSpeed=1.f,mBlendInTime=0.2f;
};

struct RAnimPackEntry {                                                       // 0x550920
    std::string mRawAnimName;
    int mLikelihood=1;
    RRawAnimBlueprint* mRawAnim=nullptr;
    void Resolve(RRuleGameRules& rules);                                      // 0x550940
};

class RAnimPackBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                              // 0x5509c0
    gpg::RType* GetClass() const override;                                     // 0x54f000
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x54f020
    void PostLoad() override;                                                 // 0x550b80
    RRawAnimBlueprint* Select(CMersenneTwister* simulationRandom) const;        // 0x550ab0

    std::vector<RAnimPackEntry> mRawAnimEntries;
    int mTotalLikelihood=0;
};

unsigned AnimRandomBelow(CMersenneTwister&,unsigned bound);                    // 0x54f040
void ANIM_RegisterReflection();
} // namespace Moho
