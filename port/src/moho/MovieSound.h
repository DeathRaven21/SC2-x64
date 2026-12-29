#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <utility>

namespace Moho {

using MoviePCM=std::uint32_t(*)(void* context,unsigned channels,float* const* planes,unsigned frames);
struct MovieSoundOutput {
    virtual ~MovieSoundOutput()=default;
    virtual void SetCallback(MoviePCM,void*)=0;
    virtual void Start()=0;
    virtual void Stop()=0;
    virtual void Reset()=0;
    virtual void SetRate(unsigned)=0;
    // A device-driven sink bounds its own read-ahead. Zero denotes a
    // pull interface without a hardware playback clock.
    virtual unsigned BufferFrames() const { return 0; }
};

struct MovieTime {
    std::uint64_t count=0,frequency=1000;
};

class MovieSound {
public:
    using Factory=std::function<std::unique_ptr<MovieSoundOutput>()>;
    explicit MovieSound(Factory make) : mCreate(std::move(make)) {}
    ~MovieSound() { Close(); }
    bool HasFactory() const { return bool(mCreate); }
    bool Open(unsigned format,unsigned channels,unsigned rate);
    void Close();
    unsigned Format() const { return 0; }               // 0xa70350
    void SetSamples(MoviePCM,void*);
    void SetAlternateSamples(MoviePCM,void*) {}         // 0xa70390
    void Start();
    void Stop();
    unsigned Status() const { return mStarted; }        // 0xa70410
    void Pause(unsigned);
    MovieTime Time() const;
    unsigned BufferFrames() const { return mOutput ? mOutput->BufferFrames() : 0; }
    std::uint64_t RenderedFrames() const { return mFrames.load(); }

private:
    static std::uint32_t Render(void*,unsigned,float* const*,unsigned);
    Factory mCreate;
    std::unique_ptr<MovieSoundOutput> mOutput;
    std::mutex mSamples;
    MoviePCM mCallback=nullptr;
    void* mContext=nullptr;
    unsigned mChannels=0,mRate=0,mStarted=0,mPause=0;
    std::atomic<std::uint64_t> mFrames{0};
};

} // namespace Moho
