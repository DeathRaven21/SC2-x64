#include "AnimControl.h"
#include "BeamGeometry.h"
#include "ScaResource.h"
#include "ScmResource.h"
#include "../gpg/FloatMath.h"
#include "gpg/Hash.h"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>

namespace Moho {
namespace {
std::atomic<std::uint32_t> nextId{};                                           // 0x18f95d0
using Key=std::pair<std::uint32_t,std::uint32_t>;
auto& BoneCache() {                                                           // 0xb31a60
    static thread_local std::map<Key,std::vector<int>> cache;
    return cache;
}
std::uint32_t Hash(const std::string& path) {
    return gpg::HashBytes(path.data(),unsigned(path.size()));
}
int Truncate(float x) {
    return x>=-2147483648.f && x<2147483648.f ? int(x) : INT32_MIN;
}
} // namespace

void AnimFade::Set(float value) {
    mValue=mStart=mTarget=value;
    mElapsed=mDuration=0;
    mZeroTicks=0;
}

void AnimFade::FadeTo(float target,float seconds) {
    if (std::fabs(seconds)<=.001f) return Set(target);
    if (mValue!=mTarget && mTarget<.001f) mValue=mPrevious=mTarget;
    mStart=gpg::LoadX87(mValue);
    mTarget=target;
    mDuration=seconds;
    mElapsed=0;
    mZeroTicks=0;
}

void AnimFade::Update(float dt) {
    if (mValue!=mTarget) {
        mElapsed+=dt;
        mValue=mElapsed>mDuration ? mTarget : (mTarget-mStart)*(mElapsed/mDuration)+mStart;
    } else if (mValue<.001f && mPrevious<.001f) {
        mZeroTicks=int(unsigned(mZeroTicks)+1);
    }
    mPrevious=gpg::LoadX87(mValue);
}

AnimControl::AnimControl(EAnimSampleMode mode,std::shared_ptr<RScaResource> animation,
                         std::shared_ptr<RScmResource> mesh)
    : mAnimation(std::move(animation)),mMesh(std::move(mesh)),mRate(1),mMode(mode) {
    MapBones();
    mId=int(nextId.fetch_add(1,std::memory_order_relaxed));
}

void AnimControl::MapBones() {
    if (!mMesh || !mAnimation) return;
    auto& cache=BoneCache();
    const Key key{Hash(mMesh->mName),Hash(mAnimation->mName)};
    if (auto it=cache.find(key);it!=cache.end()) {                              // 0xb323f0
        mBoneMap=it->second;
        return;
    }
    auto& skeleton=*mMesh->Skeleton();
    mBoneMap.resize(skeleton.Bones().size(),-1);
    for (unsigned i=0;i<mAnimation->Header().bones;++i) {
        auto* name=mAnimation->BoneName(i);
        if (!name) break;
        int index=skeleton.FindBone(name);
        if (index!=-1) mBoneMap[index]=int(i);
    }
    cache[key]=mBoneMap;                                                       // 0xb32320
}

void AnimControl::ClearBoneCache() { BoneCache().clear(); }                    // 0xb33620

float AnimControl::Duration() const {
    return mAnimation ? mAnimation->Header().duration : 0;
}

bool AnimControl::SetTime(float time) {
    if (!mAnimation) return false;
    mPreviousTime=gpg::LoadX87(mTime);
    mTime=time;
    float duration=Duration();
    if (mMode==EAnimSampleMode::LoopReverse || mMode==EAnimSampleMode::Loop) {
        if (time<0) {
            auto n=Truncate(time/duration);
            auto magnitude=n<0 ? 0u-unsigned(n) : unsigned(n);
            time+=float(int(magnitude+1))*duration;
        }
    } else if (!(time>0)) time=0;
    if (mMode==EAnimSampleMode::LoopForward || mMode==EAnimSampleMode::Loop)
        time-=float(Truncate(time/duration))*duration;
    else if (time>duration) time=duration;
    mSampleTime=time<duration ? time : duration;
    if (mSampleTime<0) mSampleTime=0;
    return PrepareSample();
}

bool AnimControl::PrepareSample() { return Context(mSample); }

bool AnimControl::Context(AnimSampleContext& context) const {
    if (!mAnimation || !mAnimation->Header().frames) {
        context={};
        return false;
    }
    auto& h=mAnimation->Header();
    float x=(float(int(h.frames-1))/h.duration)*mSampleTime;
    int first=h.duration==0 ? 0 : Truncate(std::floor(x));
    if (first<0 || unsigned(first)>=h.frames) {
        context={};
        return false;
    }
    context.mFraction=x-float(first);
    context.mComplement=1.f-context.mFraction;
    // Use indices in place of pointers into possibly unaligned file storage.
    context.mFirstFrame=unsigned(first);
    context.mSecondFrame=(context.mFirstFrame+1)%h.frames;
    context.mValid=true;
    return true;
}

bool AnimControl::Sample(int index,VTransform& out) const {
    if (!mAnimation || unsigned(index)>=mBoneMap.size() || mBoneMap[index]<0) return false;
    if (mSample.mValid) return Sample(index,mSample,out);
    AnimSampleContext temp;
    return Context(temp) && Sample(index,temp,out);
}

bool AnimControl::Sample(int index,const AnimSampleContext& context,VTransform& out) const {
    if (!mAnimation || unsigned(index)>=mBoneMap.size()) return false;
    int bone=mBoneMap[index];
    if (bone<0) return false;
    VTransform first,second;
    float fraction,complement;
    if (std::int32_t(mAnimation->Header().version)>100) {
        ScaKey a,b;
        if (!mAnimation->FindKeys(bone,mSampleTime,a,b)) return false;
        fraction=(mSampleTime-a.time)/(b.time-a.time);
        complement=1.f-fraction;
        first={a.rotation,a.position};
        second={b.rotation,b.position};
    } else {
        ScaTransform a,b;
        if (!context.mValid || !mAnimation->DenseBone(context.mFirstFrame,bone,a) ||
            !mAnimation->DenseBone(context.mSecondFrame,bone,b)) return false;
        fraction=context.mFraction;
        complement=context.mComplement;
        first={a.rotation,a.position};
        second={b.rotation,b.position};
    }
    if (fraction<.001f) out=first;
    else if (complement<.001f) out=second;
    else {
        out.position=(second.position-first.position)*fraction+first.position;
        out.rotation=draw::Nlerp(first.rotation,second.rotation,fraction);
    }
    return true;
}
} // namespace Moho
