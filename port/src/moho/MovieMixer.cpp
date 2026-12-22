#include "MovieMixer.h"
#include "CommandLine.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Moho {
MovieMixer::MovieMixer(audio::MovieOutput* host,const CommandLine* args,
                       std::unique_ptr<MovieAudioPump> pump) // 0xb349e0
    : mOutput(host),mArgs(args),mPump(std::move(pump)) {}

std::unique_ptr<MovieMixer> MovieMixer::Create(bool initialized,audio::MovieOutput* host,
        const CommandLine* args,std::unique_ptr<MovieAudioPump> pump) { // 0xb34ff0
    if (!initialized || !pump) return {};
    auto mixer=std::unique_ptr<MovieMixer>(new MovieMixer(host,args,std::move(pump)));
    if (!mixer->mPump->Start(1,10,[p=mixer.get()]{ p->Tick(); })) return {};
    mixer->Fill();
    return mixer;
}

MovieMixer::~MovieMixer() { // 0xb35070, 0xb34af0
    mPump->Stop();
    if (mChannel) mOutput->Stop(*mChannel);
    if (mStream) mOutput->Release(*mStream);
}

void MovieMixer::Log(const char* format,int value) {
    char line[128];
    std::snprintf(line,sizeof line,format,value);
    mOutput->Log(line);
}

void MovieMixer::SetRate(unsigned rate) { Configure(rate); }
bool MovieMixer::Configure(unsigned rate) { // 0xb34ba0
    const bool available=mOutput && mOutput->Available();
    {
        std::lock_guard lock(mLock);
        mRate=rate;
        if (mArgs && mArgs->Find("/nocriaudio")) { mDisabled=true; return true; }
        if (mArgs && mArgs->Find("/crireport")) mReport=true;
        if (!available) { mDisabled=true; return true; }
    }
    std::vector<std::string> values;
    int decode=2048;
    if (mArgs && mArgs->Find("/cridecodebuffersize",1,&values)) {
        decode=std::atoi(values[0].c_str());
        Log("**** CRI FMOD DecodeBufferStream [%d]",decode);
    }
    audio::MovieOutput::Format format{0x8000000,2,rate,2,unsigned(decode)};
    if (!mOutput->Create(0x4ca,format,*this,mStream) || !mStream) return false;
    mOutput->Pause(mChannel,true);
    if (!mOutput->Play(*mStream,-1,false,mChannel) || !mChannel) return false;
    auto* group=mOutput->FindGroup("VO");
    if (!group) return false;
    mOutput->SetGroup(*mChannel,*group);
    audio::MovieOutput::Mix mix{};
    mOutput->GetMix(*mChannel,mix);
    mix[2]=std::uint32_t(-10000);
    mix[17]|=0xf0;
    if (!mOutput->SetMix(*mChannel,mix))
        mOutput->Log("CRI FMOD: unable to set wet/dry mix on CRIMovie ");
    mOutput->SetCallback(*mChannel,*this);
    bool isVirtual=mOutput->IsVirtual(*mChannel);
    std::lock_guard lock(mLock);
    if (isVirtual) mVirtual=true;
    mChunk=2048;
    if (mArgs && mArgs->Find("/crisamplesize",1,&values)) {
        auto requested=std::min(std::atoi(values[0].c_str()),int(Block));
        Log("**** CRI FMOD SampleSize [%d]",requested);
        mChunk=unsigned(std::max(0,requested));
    }
    return true;
}

void MovieMixer::Start() { // 0xb350e0
    { std::lock_guard lock(mLock); mStarted=true; }
    if (mOutput) mOutput->Pause(mChannel,false);
}

void MovieMixer::Stop() { // 0xb35110
    { std::lock_guard lock(mLock); mStarted=false; }
    if (mOutput) mOutput->Pause(mChannel,true);
}

void MovieMixer::SetCallback(MoviePCM fn,void* context) { // 0xb35140
    std::lock_guard lock(mLock);
    mCallback=fn;
    mContext=context;
}

int MovieMixer::ChannelCallback(int type,int value) { // 0xb34830
    if (type==1) {
        std::lock_guard lock(mLock);
        mVirtual=value>0;
    }
    return 0;
}

int MovieMixer::Buffered() const { // 0xb34f90
    std::lock_guard lock(mLock);
    const auto written=std::int32_t(mWriteWraps),read=std::int32_t(mReadWraps);
    if (read<written) return int(mWrite)-int(mRead)+int(Capacity);
    return read==written ? int(mWrite)-int(mRead) : 0;
}

void MovieMixer::Tick() { // 0xb353a0
    std::lock_guard lock(mLock);
    if (mDisabled || mVirtual || Buffered()<8192) Fill();
}

void MovieMixer::Fill() { // 0xb351a0
    std::lock_guard lock(mLock);
    unsigned count=mChunk;
    if (mCallback && mStarted) {
        float* planes[]{mSamples[0],mSamples[1]};
        count=std::min(mCallback(mContext,2,planes,mChunk),Block);
        mWriting=true;
    } else {
        std::memset(mSamples,0,sizeof mSamples);
    }
    if (mWriting) for (unsigned i=0;i<count;++i) {
        for (unsigned c=0;c<2;++c) mRing[c][mWrite]=mSamples[c][i]*32767.f;
        if (++mWrite==Capacity) { ++mWriteWraps; mWrite=0; }
    }
    if (!mReport || !mOutput) return;
    if (mSkips!=mLastSkips) Log(" **** FMOD read thread skipping [%d]",int(mLastSkips=mSkips));
    if (mStarved!=mLastStarved) Log(" **** FMOD read thread starving [%d]",int(mLastStarved=mStarved));
}

int MovieMixer::StreamCallback(void* data,unsigned bytes) { // 0xb34880
    std::lock_guard lock(mLock);
    bool skipped=std::int32_t(mWriteWraps-mReadWraps)>1 || int(mWrite)-int(mRead)>0x10000;
    if (skipped) {
        // Retain 16,384 frames. Normalize a negative original index to the
        // preceding ring segment before touching either sample array.
        mReadWraps=mWriteWraps-unsigned(mWrite<0x4000);
        mRead=(mWrite+Capacity-0x4000)%Capacity;
    }
    auto* dst=static_cast<unsigned char*>(data);
    bool starved=false;
    for (unsigned frame=0;frame<bytes/4;++frame) {
        if (mRead>=mWrite && std::int32_t(mReadWraps)>=std::int32_t(mWriteWraps)) starved=true;
        for (unsigned c=0;c<2;++c) {
            float value=starved ? 0 : mRing[c][mRead];
            // cvttss2si keeps only the low 16 bits. Its invalid result has a
            // zero low word for nonfinite or out-of-range samples.
            std::uint16_t sample=value>=-2147483648.f && value<2147483648.f ?
                std::uint16_t(std::int32_t(value)) : 0;
            std::memcpy(dst,&sample,2);
            dst+=2;
        }
        if (!starved && ++mRead==Capacity) { mRead=0; ++mReadWraps; }
    }
    if (skipped) ++mSkips;
    if (starved) ++mStarved;
    return 0;
}
} // namespace Moho
