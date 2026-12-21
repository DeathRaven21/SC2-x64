#pragma once
#include "TransformReflect.h"
#include <memory>
#include <vector>

namespace Moho {
class RScaResource;
class RScmResource;

enum class EAnimSampleMode : int { Clamp,LoopForward,LoopReverse,Loop };
struct AnimSampleContext {
    float mFraction=-1,mComplement=-1;
    unsigned mFirstFrame=0,mSecondFrame=0;
    bool mValid=false;
};
class AnimFade {
public:
    float mValue=0,mElapsed=0,mDuration=0,mStart=0,mTarget=0,mPrevious=0;
    int mZeroTicks=0;
    void Set(float value);                                                     // 0xb34600
    void FadeTo(float target,float seconds);                                   // 0xb34560
    void Update(float dt);                                                      // 0xb34630
};

class AnimControl {
public:
    AnimControl()=default;                                                     // 0xb317c0
    AnimControl(const AnimControl& other)                                      // 0xb315a0, 0xb316b0
        : mFade(other.mFade),mAnimation(other.mAnimation),mMesh(other.mMesh),
          mSampleTime(other.mSampleTime),mTime(other.mTime),mPreviousTime(other.mPreviousTime),
          mUnknown38(other.mUnknown38),mRate(other.mRate),mBoneMap(other.mBoneMap),
          mMode(other.mMode),mId(other.mId),mUsePreviousTime(other.mUsePreviousTime),
          mUnknown69(other.mUnknown69) {}
    ~AnimControl()=default;                                                    // 0xb31870

    AnimControl(EAnimSampleMode,std::shared_ptr<RScaResource>,std::shared_ptr<RScmResource>); // 0xb31420
    void MapBones();                                                          // 0xb31b00
    static void ClearBoneCache();
    float Duration() const;                                                   // 0xb31980
    const auto& Animation() const { return mAnimation; }                        // 0xb31990
    bool SetTime(float time);                                                 // 0xb319a0
    bool PrepareSample();                                                      // 0xb31950
    void ClearSample() { mSample={}; }                                         // 0xb31960
    bool Context(AnimSampleContext&) const;                                    // 0xb31d50
    bool Sample(int bone,VTransform&) const;                                   // 0xb31ce0
    bool Sample(int bone,const AnimSampleContext&,VTransform&) const;           // 0xb31e30

    AnimFade mFade;
    std::shared_ptr<RScaResource> mAnimation;
    std::shared_ptr<RScmResource> mMesh;
    float mSampleTime=0,mTime=0,mPreviousTime=0,mUnknown38=0,mRate=0;
    std::vector<int> mUnknown40,mBoneMap;
    EAnimSampleMode mMode{};
    int mId=0;
    bool mUsePreviousTime=false,mUnknown69=false;
    AnimSampleContext mSample;
};

void ANIMCONTROL_RegisterReflection();
} // namespace Moho
