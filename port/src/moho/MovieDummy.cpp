#include "MovieDummy.h"
#include <algorithm>

namespace Moho {
MovieDummy::MovieDummy(Clock milliseconds,std::unique_ptr<MovieAudioPump> pump) // 0xa70960
    : mClock(std::move(milliseconds)),mPump(std::move(pump)) {}

std::unique_ptr<MovieDummy> MovieDummy::Create(Clock clock,std::unique_ptr<MovieAudioPump> pump) { // 0xa70a10
    if (!pump || !clock) return {};
    auto out=std::unique_ptr<MovieDummy>(new MovieDummy(std::move(clock),std::move(pump)));
    out->mLast=out->mClock();
    if (!out->mPump->Start(2,10,[p=out.get()] { p->Tick(); })) return {};
    return out;
}

MovieDummy::~MovieDummy() { mPump->Stop(); } // 0xa70ad0

void MovieDummy::Start() { // 0xa70b70
    std::lock_guard lock(mLock);
    mStarted=true;
}

void MovieDummy::Stop() { // 0xa70ba0
    std::lock_guard lock(mLock);
    mStarted=false;
    mRemainder=0;
}

void MovieDummy::SetCallback(MoviePCM callback,void* context) { // 0xa70bd0
    std::lock_guard lock(mLock);
    mCallback=callback;
    mContext=context;
}

void MovieDummy::SetRate(unsigned frequency) { // 0xa70c10
    std::lock_guard lock(mLock);
    mRate=frequency;
}

void MovieDummy::Tick() { // 0xa70c40
    std::lock_guard lock(mLock);
    const std::uint32_t now=mClock();
    // The original subtracts one extra millisecond at wrap and performs
    // the sample-rate multiplication in 32 bits before dividing.
    const std::uint32_t elapsed=now-mLast-std::uint32_t(now<mLast);
    const unsigned frames=std::min(4096u,(elapsed*mRate)/1000u+mRemainder);
    mRemainder=frames%128;
    if (mCallback && mStarted) {
        float* channels[6];
        for (unsigned i=0;i<6;++i) channels[i]=mSamples[i];
        mCallback(mContext,6,channels,frames-mRemainder);
    }
    mLast=now;
}
} // namespace Moho
