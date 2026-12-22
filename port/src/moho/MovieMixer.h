#pragma once
#include "MovieAudioPump.h"
#include "MovieSound.h"
#include "VoiceBuffer.h"

namespace Moho {
class MovieMixer;
namespace audio {
// The mixer borrows the MovieMixer for its stream and channel callbacks.
// It must retire both callbacks before the corresponding handle is released.
struct MovieOutput {
    using Stream=VoiceOutput::Stream;
    using Channel=VoiceOutput::Channel;
    using Group=VoiceOutput::Group;
    using Format=VoiceOutput::Format;
    using Mix=VoiceOutput::Mix;
    virtual ~MovieOutput()=default;
    virtual bool Available()=0;
    virtual bool Create(unsigned mode,const Format&,MovieMixer&,Stream*&)=0;
    virtual void Pause(Channel*,bool)=0;
    virtual bool Play(Stream&,int index,bool paused,Channel*&)=0;
    virtual Group* FindGroup(const char*)=0;
    virtual void SetGroup(Channel&,Group&)=0;
    virtual void GetMix(Channel&,Mix&)=0;
    virtual bool SetMix(Channel&,const Mix&)=0;
    virtual void SetCallback(Channel&,MovieMixer&)=0;
    virtual bool IsVirtual(Channel&)=0;
    virtual void Stop(Channel&)=0;
    virtual void Release(Stream&)=0;
    virtual void Log(const char*)=0;
};
} // namespace audio

class MovieMixer final : public MovieSoundOutput {
public:
    static std::unique_ptr<MovieMixer> Create(bool initialized,audio::MovieOutput*,
        const CommandLine* args=nullptr,std::unique_ptr<MovieAudioPump> pump=MovieAudioPump::Create());
    ~MovieMixer() override;

    void SetCallback(MoviePCM,void*) override;
    void Start() override;
    void Stop() override;
    void Reset() override {}
    void SetRate(unsigned) override;
    bool Configure(unsigned);
    int ChannelCallback(int type,int value);
    int StreamCallback(void* data,unsigned bytes);
    int Buffered() const;

private:
    explicit MovieMixer(audio::MovieOutput*,const CommandLine*,std::unique_ptr<MovieAudioPump>);
    void Tick();
    void Fill();
    void Log(const char*,int);
    static constexpr unsigned Capacity=0x20000,Block=0x8000;
    audio::MovieOutput* mOutput;
    const CommandLine* mArgs;
    audio::MovieOutput::Stream* mStream=nullptr;
    audio::MovieOutput::Channel* mChannel=nullptr;
    std::unique_ptr<MovieAudioPump> mPump;
    mutable std::recursive_mutex mLock;
    MoviePCM mCallback=nullptr;
    void* mContext=nullptr;
    bool mStarted=false,mWriting=false,mDisabled=false,mVirtual=false,mReport=false;
    unsigned mRate=48000,mChunk=2048;
    unsigned mWrite=0,mRead=0,mWriteWraps=0,mReadWraps=0;
    unsigned mSkips=0,mLastSkips=0,mStarved=0,mLastStarved=0;
    float mSamples[2][Block]{};
    float mRing[2][Capacity]{};
};

} // namespace Moho
