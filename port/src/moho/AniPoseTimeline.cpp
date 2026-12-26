#include "AniPose.h"
#include "SimPrecision.h"
#include "AnimControl.h"
#include "SimulationTime.h"
#include "STIEntityInfo.h"

namespace Moho {
namespace {

SAnimInterp Interpolation(AnimControl* from,AnimControl* to) {                 // 0x5eeef0
    SAnimInterp v;
    if (to) {
        if (to->mRate<0) v.mTime[0]=to->Duration();
        if (to->mUsePreviousTime) {
            v.mTime[0]=to->mPreviousTime;
            to->mUsePreviousTime=false;
        }
    }
    if (from) {
        v.mTime[0]=from->mTime;
        v.mWeight[0]=from->mFade.mValue;
    }
    auto* start=from ? from : to;
    auto* end=to ? to : from;
    v.mTime[1]=end->mTime;
    v.mWeight[1]=end->mFade.mValue;
    v.mId=start->mId;
    v.mControl=std::make_shared<AnimControl>(*start);
    return v;
}
} // namespace

void CAniPose::BuildInterpolation(CAniPose& start,CAniPose& end) {             // 0x5ef750
    mControls.clear();
    mInterp.clear();
    auto add=[this](AnimControl* a,AnimControl* b) {
        if (!a && !b) return;
        auto v=Interpolation(a,b);
        mControls.push_back(v.mControl);
        mInterp.push_back(std::move(v));
    };
    auto& a=start.mControls;
    auto& b=end.mControls;
    std::size_t i=0,j=0;
    while (i<a.size() && j<b.size()) {
        if (!a[i]) { ++i; continue; }
        if (!b[j]) { ++j; continue; }
        if (a[i]->mId==b[j]->mId) add(a[i++].get(),b[j++].get());
        else if (a[i]->mId<b[j]->mId) add(a[i++].get(),nullptr);
        else add(nullptr,b[j++].get());
    }
    // At 0x5ef880 the first tail passes the same control in both registers.
    for (;i<a.size();++i) add(a[i].get(),a[i].get());
    for (;j<b.size();++j) add(nullptr,b[j].get());
}

float CAniPose::UpdateInterpolation(float fraction) {                         // 0x5ef9a0
    float total=0;
    for (auto& v:mInterp) {
        if (!v.mControl) continue;
        v.mControl->SetTime((v.mTime[1]-v.mTime[0])*fraction+v.mTime[0]);
        float weight=(v.mWeight[1]-v.mWeight[0])*fraction+v.mWeight[0];
        v.mControl->mFade.Set(weight);
        total=weight+total;
    }
    return total;
}

void CAniPose::SyncUserAnimations(const std::vector<SSTIUserThreadAnimationInfo>& input) { // 0x5ef150
    auto make=[this](const SSTIUserThreadAnimationInfo& src) {
        SUserThreadAnim item;
        item.mRate=src.mRate;
        item.mStartTick=float(src.mStartTick);
        item.mId=int(src.mId);
        auto mode=src.mLooping ? EAnimSampleMode::Loop : EAnimSampleMode::Clamp;
        item.mControl=std::make_shared<AnimControl>(mode,src.mAnimation,mMesh);
        return item;
    };
    auto src=input.begin();
    auto dst=mUserAnims.begin();
    while (src!=input.end() && dst!=mUserAnims.end()) {
        if (int(src->mId)==dst->mId) {
            ++src;
            ++dst;
        } else if (int(src->mId)<dst->mId) {
            // The original leaves the cursor on the inserted element.
            dst=mUserAnims.insert(dst,make(*src++));
        } else dst=mUserAnims.erase(dst);
    }
    while (src!=input.end()) {
        auto item=make(*src++);
        item.mControl->mFade.Set(1);
        dst=mUserAnims.insert(dst,std::move(item))+1;
    }
    mUserAnims.erase(dst,mUserAnims.end());
    mUserControls.clear();
    for (auto& item:mUserAnims) mUserControls.push_back(item.mControl);
}

bool CAniPose::UpdateUserAnimations(unsigned tick,float fraction) {           // 0x5ef610
    float offset=fraction*SecondsPerTick;
    for (auto& v:mUserAnims) {
        if (!v.mControl) continue;
        // Round the tick first, subtract at the caller's precision
        // and use the low word of the truncated result.
        double elapsed=SimPrecision::Single() ? float(tick)-v.mStartTick : double(float(tick))-v.mStartTick;
        unsigned count=elapsed>=-0x1p63 && elapsed<0x1p63 ? unsigned(std::int64_t(elapsed)) : 0;
        v.mControl->SetTime(SimPrecision::Single() ? float(count)*SecondsPerTick+offset
                                                   : float(double(count)*SecondsPerTick+offset));
    }
    return !mUserAnims.empty();
}

void CAniPose::UpdateFades(float dt) {                                        // 0x5efde0
    for (auto it=mControls.begin();it!=mControls.end();) {
        if (*it) (*it)->mFade.Update(dt);
        if (!*it || (*it)->mFade.mZeroTicks>3) it=mControls.erase(it);
        else ++it;
    }
}
} // namespace Moho
