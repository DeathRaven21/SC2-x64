#include "MovieXAudio.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cstring>

namespace Moho {

MovieXAudioSystem::~MovieXAudioSystem() {
    if (mRefs) Clear();
}

bool MovieXAudioSystem::Acquire() { // 0xa70e40, 0xa70d40
    std::lock_guard lock(mLock);
    if (++mRefs!=1) return true;
    mHost.Enter();
    mEngine=mHost.CreateEngine();
    if (mEngine && mHost.Initialize(0,~0u)) mMaster=mHost.CreateMaster(0,48000);
    if (!mMaster) {
        Clear();
        return false;
    }
    mChannels=mHost.MasterChannels();
    return true;
}

void MovieXAudioSystem::Clear() {
    if (mMaster) mHost.DestroyMaster();
    if (mEngine) mHost.ReleaseEngine();
    mMaster=mEngine=false;
    mRefs=mChannels=0;
    mHost.Leave();
}

void MovieXAudioSystem::Release() { // 0xa70eb0
    std::lock_guard lock(mLock);
    if (mRefs && --mRefs==0) Clear();
}

MovieXAudio::MovieXAudio(std::unique_ptr<MovieAudioPump> pump) // 0xa70d90
    : mPump(std::move(pump)) {}

std::unique_ptr<MovieXAudio> MovieXAudio::Create(MovieXAudioSystem& system,std::unique_ptr<MovieAudioPump> pump) { // 0xa70f30
    if (!pump) return {};
    auto out=std::unique_ptr<MovieXAudio>(new MovieXAudio(std::move(pump)));
    {
        std::lock_guard lock(system.mLock);
        if (!system.mRefs) return {};
        out->mVoice=system.mHost.CreateVoice({},2.0f);
        if (!out->mVoice) return {};
        if (system.mChannels==2) {
            constexpr float halfPower=0.70710677f;
            constexpr float matrix[]={1,0,halfPower,0,halfPower,0,0,1,halfPower,0,0,halfPower};
            out->mVoice->SetMatrix(6,2,matrix);
        }
    }
    if (!out->mPump->Start(2,10,[p=out.get()] { p->Tick(); })) return {};
    out->Fill();
    out->mVoice->Start();
    return out;
}

MovieXAudio::~MovieXAudio() { // 0xa710e0
    mPump->Stop();
    if (mVoice) {
        mVoice->Stop();
        mVoice->Flush();
        mVoice->Destroy();
    }
}

void MovieXAudio::Start() { // 0xa71180
    std::lock_guard lock(mLock);
    mPlaying=true;
}

void MovieXAudio::Stop() { // 0xa711b0
    std::lock_guard lock(mLock);
    mPlaying=false;
}

void MovieXAudio::SetCallback(MoviePCM callback,void* context) { // 0xa711e0
    std::lock_guard lock(mLock);
    mCallback=callback;
    mContext=context;
}

void MovieXAudio::SetRate(unsigned rate) { // 0xa71220
    mVoice->SetRatio(float(static_cast<long double>(rate)*(1.f/48000.f)));
}

void MovieXAudio::Fill() { // 0xa71250
    std::lock_guard lock(mLock);
    unsigned frames=Frames;
    if (mCallback && mPlaying) {
        float* planes[6];
        for (unsigned i=0;i<6;++i) planes[i]=mPlanes[i];
        frames=std::min(Frames,mCallback(mContext,6,planes,Frames));
    } else {
        std::memset(mPlanes,0,sizeof mPlanes);
    }
    if (frames) {
        constexpr unsigned source[]={0,1,4,5,2,3};
        auto* data=mOutput[mIndex];
        for (unsigned i=0;i<frames;++i)
            for (unsigned ch=0;ch<6;++ch)
                data[i*6+ch]=gpg::LoadX87(mPlanes[source[ch]][i]);
        mVoice->Submit(data,frames*24);
    }
    // A callback returning zero consumes a slot without submitting a buffer.
    mIndex=(mIndex+1)%Blocks;
}

void MovieXAudio::Tick() { // 0xa713f0
    for (unsigned i=mVoice->Queued();i<Blocks;++i) Fill();
}

} // namespace Moho
