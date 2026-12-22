#pragma once
#include "MovieAudioPump.h"
#include "MovieSound.h"

namespace Moho {

// Silent output still consumes samples so the player's audio clock advances.
class MovieDummy final : public MovieSoundOutput {
public:
    using Clock=std::function<std::uint32_t()>;
    static std::unique_ptr<MovieDummy> Create(Clock milliseconds,
        std::unique_ptr<MovieAudioPump> pump=MovieAudioPump::Create());
    ~MovieDummy() override;
    void SetCallback(MoviePCM,void*) override;
    void Start() override;
    void Stop() override;
    void Reset() override {}                               // 0xa70c00
    void SetRate(unsigned) override;

private:
    MovieDummy(Clock,std::unique_ptr<MovieAudioPump>);
    void Tick();
    Clock mClock;
    std::unique_ptr<MovieAudioPump> mPump;
    std::recursive_mutex mLock;
    MoviePCM mCallback=nullptr;
    void* mContext=nullptr;
    bool mStarted=false;
    std::uint32_t mLast=0,mRate=48000,mRemainder=0;
    float mSamples[8][4096]{};
};

} // namespace Moho
