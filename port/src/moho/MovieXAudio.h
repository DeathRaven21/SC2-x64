#pragma once
#include "MovieAudioPump.h"
#include "MovieSound.h"

namespace Moho {

// Secondary six-channel output interface. The platform supplies the audio
// engine and voice handles. All operations on a voice finish before Destroy.
struct MovieXAudioHost {
    struct Format {
        unsigned channels=6,rate=48000,bytesPerSecond=1152000;
        unsigned blockAlign=24,bits=32,channelMask=0x3f;
        unsigned tag=0xfffe,extraBytes=22,validBits=32,sampleFormat=3;
    };
    struct Voice {
        virtual ~Voice()=default;
        virtual void SetMatrix(unsigned sources,unsigned destinations,const float* levels)=0;
        virtual void Start()=0;
        virtual void Stop()=0;
        virtual void Flush()=0;
        virtual void Destroy()=0;
        virtual unsigned Queued()=0;
        virtual void Submit(const float* data,unsigned bytes)=0;
        virtual void SetRatio(float)=0;
    };
    virtual ~MovieXAudioHost()=default;
    virtual void Enter()=0;
    virtual void Leave()=0;
    virtual bool CreateEngine()=0;
    virtual bool Initialize(unsigned flags,unsigned processors)=0;
    virtual void ReleaseEngine()=0;
    virtual bool CreateMaster(unsigned channels,unsigned rate)=0;
    virtual unsigned MasterChannels()=0;
    virtual void DestroyMaster()=0;
    virtual Voice* CreateVoice(const Format&,float maxRatio)=0;
};

class MovieXAudioSystem {
public:
    explicit MovieXAudioSystem(MovieXAudioHost& host) : mHost(host) {}
    ~MovieXAudioSystem();
    bool Acquire();
    void Release();
private:
    friend class MovieXAudio;
    void Clear();
    MovieXAudioHost& mHost;
    std::mutex mLock;
    unsigned mRefs=0,mChannels=0;
    bool mEngine=false,mMaster=false;
};

// Release the output before releasing the final MovieXAudioSystem reference.
class MovieXAudio final : public MovieSoundOutput {
public:
    static std::unique_ptr<MovieXAudio> Create(MovieXAudioSystem&,
        std::unique_ptr<MovieAudioPump> pump=MovieAudioPump::Create());
    ~MovieXAudio() override;
    void Start() override;
    void Stop() override;
    void SetCallback(MoviePCM,void*) override;
    void Reset() override {}                                // 0xa71210
    void SetRate(unsigned) override;
    unsigned BufferFrames() const override { return Blocks*Frames; }
private:
    explicit MovieXAudio(std::unique_ptr<MovieAudioPump>);
    void Fill();
    void Tick();
    std::unique_ptr<MovieAudioPump> mPump;
    MovieXAudioHost::Voice* mVoice=nullptr;
    std::recursive_mutex mLock;
    bool mPlaying=false;
    MoviePCM mCallback=nullptr;
    void* mContext=nullptr;
    unsigned mIndex=0;
    static constexpr unsigned Blocks=4,Frames=512;
    float mPlanes[6][Frames]{};
    float mOutput[Blocks][6*2048]{};
};

} // namespace Moho
