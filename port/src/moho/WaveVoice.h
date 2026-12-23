#pragma once
#include "AudioBank.h"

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
