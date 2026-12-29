#pragma once
#include "MovieSound.h"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace Moho {
// One instance belongs to one video decoder. Only the sound output thread
// consumes samples. Stop retires that callback before changing the stream.
class UsmAudio final {
public:
    explicit UsmAudio(MovieSound&);
    ~UsmAudio();
    bool Enabled() const { return mSound.HasFactory(); }

    // The directory and packets are indexed by the USM channel byte.
    void Header(unsigned id,unsigned rate,unsigned channels,unsigned samples);
    void Data(unsigned id,const std::uint8_t*,std::size_t);
    void Reject(unsigned id);
    void Finish();
    void Start(int channel);
    void Pause(bool);
    MovieTime Update(MovieTime video);
    void Stop();
private:
    struct Stream;
    static std::uint32_t Render(void*,unsigned,float* const*,unsigned);
    unsigned Read(unsigned channels,float* const* planes,unsigned frames);

    MovieSound& mSound;
    std::array<std::unique_ptr<Stream>,256> mTracks;
    std::array<bool,256> mRejected{};
    Stream* mPlaying=nullptr;
    std::atomic<unsigned> mVideoSample{0};
};
} // namespace Moho
