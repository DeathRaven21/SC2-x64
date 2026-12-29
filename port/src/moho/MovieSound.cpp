#include "MovieSound.h"
#include <cstring>

namespace Moho {

bool MovieSound::Open(unsigned,unsigned channels,unsigned rate) { // 0xa702e0
    if (!channels) return false;
    mOutput=mCreate ? mCreate() : nullptr;
    if (!mOutput) return false;
    mChannels=channels;
    mOutput->SetRate(rate);
    mRate=rate;
    return true;
}

void MovieSound::Close() { // 0xa70330
    if (!mOutput) return;
    mOutput.reset();
    mChannels=0;
}

void MovieSound::SetSamples(MoviePCM callback,void* context) { // 0xa70360
    {
        std::lock_guard lock(mSamples);
        mCallback=callback;
        mContext=context;
    }
    if (mOutput) mOutput->SetCallback(Render,this);
}

void MovieSound::Start() { // 0xa703a0
    if (!mOutput) return;
    mStarted=1;
    // Start can release the first device callback immediately.
    mFrames=0;
    mOutput->Start();
}

void MovieSound::Stop() { // 0xa703d0
    if (!mOutput) return;
    mOutput->Stop();
    mOutput->SetCallback(nullptr,nullptr);
    mStarted=0;
    mFrames=0;
}

void MovieSound::Pause(unsigned pause) { // 0xa70420
    if (!mOutput) return;
    mPause=pause;
    if (pause==1) mOutput->Stop();
    else mOutput->Start();
}

MovieTime MovieSound::Time() const { // 0xa70450
    return {mRate ? mFrames.load()*1000/mRate : 0,1000};
}

std::uint32_t MovieSound::Render(void* value,unsigned channels,float* const* planes,unsigned frames) { // 0xa704c0
    auto& player=*static_cast<MovieSound*>(value);
    MoviePCM callback;
    void* context;
    {
        std::lock_guard lock(player.mSamples);
        callback=player.mCallback;
        context=player.mContext;
    }
    if (!callback) return 0;
    const bool mono=player.mChannels==1;
    auto actual=callback(context,mono ? 1 : channels,planes,frames);
    // The stereo mixer asks for the entire buffer here, even on a short return.
    if (mono && channels>=2 && frames)
        std::memcpy(planes[1],planes[0],sizeof(float)*frames);
    player.mFrames+=actual;
    return actual;
}

} // namespace Moho
