#pragma once
#include "AudioBank.h"
#include <array>

namespace Moho::audio {

// One interleaved mono or stereo PCM wave on the 48 kHz mixer timeline.
// All reads and rate changes live on the mixer thread. The bank stays open
// and unchanged for the lifetime of all its voices.
class WaveVoice {
public:
    static constexpr unsigned OutputRate=48000;
    bool Start(AudioBank& bank,size_t index,bool loop);
    bool Rate(double multiplier);
    void ExitLoop() { looping=false; }
    void Stop() { active=false; }
    bool Playing() const { return active; }
    bool Failed() const { return failed; }
    uint32_t Frame() const { return uint32_t(phase/one); }

    // Add to an existing stereo mix. Return the number of frames rendered,
    // stopping at the end of a one-shot or the first failed bank read.
    unsigned Mix(float* out,unsigned frames,float left,float right);

    // One route per event. Preserve stereo for 2D sounds, pan world
    // sources to the output speakers as a single point.
    // Project fades use rendered frames. Splitting an output block or
    // rendering faster than real time must not change the envelope.
    struct Fade {
        uint64_t elapsed=0,duration=0;
        float start=1.f;
        bool release=false;
        float Gain(unsigned offset=0) const {
            if (elapsed+offset>=duration) return release?0.f:1.f;
            const float t=float(elapsed+offset)/float(duration);
            return release?start*(1.f-t):t;
        }
    };
    struct Route {
        std::array<float,8> gain{};
        unsigned width=2;
        bool spatial=false;
        Fade fade;
    };
    unsigned Mix(float* out,unsigned frames,const Route&,float scale);

private:
    struct Stereo { float left,right; };
    bool Fetch(uint32_t frame,Stereo& sample);
    // Use an integral clock so an unpitched source has no drift even when
    // split across uneven callbacks or repeatedly wrapped at a loop point.
    static constexpr uint64_t one=uint64_t(OutputRate)<<16;
    uint64_t phase=0,step=one;
    AudioBank* bank=nullptr;
    size_t index=0;
    uint32_t cached=0,first=0;
    std::vector<int16_t> pcm;
    bool active=false,looping=false,failed=false;
};

} // namespace Moho::audio
