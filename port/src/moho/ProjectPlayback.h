#pragma once
#include "AudioMixer.h"
#include <cstdint>
#include <type_traits>

namespace Moho::audio {

// One block of event controls and one interleaved speaker mix. This interface
// carries neither file data nor pointers. It has identical x86 and x64 layout.
struct ProjectFrame {
    static constexpr uint32_t voices=100, buses=128, controls=32, frames=512, rate=48000;
    static constexpr uint32_t maxSpeakers=8;
    static constexpr bool Supported(unsigned speakers) {
        return speakers==2 || speakers==6 || speakers==8;
    }
    struct Vector { float x,y,z; };
    struct Bus {
        char path[128];
        float volume;
        uint32_t muted;
    };
    struct Control {
        uint32_t change,reset;
        float value;
    };
    struct Voice {
        char path[384];
        uint32_t id,located,release;
        float volume;
        Vector position;
        uint32_t count;
        Control params[controls];
    };
    struct Request {
        Vector listener,forward,up;
        Reverb reverb;
        float compressor[4];
        uint32_t busCount,voiceCount;
        Bus bus[buses];
        Voice voice[voices];
    };
    enum Status : uint32_t { Playing, Finished, Rejected, Failed };
    struct Response {
        uint32_t channels; // Active voices, independent of the speaker layout.
        Status state[voices];
        float samples[frames*maxSpeakers];
    };
    Request input;
    Response output;
};
static_assert(std::is_trivially_copyable_v<ProjectFrame> && alignof(ProjectFrame)==4);
static_assert(sizeof(ProjectFrame::Request)==44+sizeof(Reverb)+4*4+128*136+100*(384+32+32*12));
static_assert(sizeof(ProjectFrame::Response)==4*(1+100+8*512));

class ProjectPlayback {
public:
    virtual ~ProjectPlayback()=default;
    // The speaker layout stays fixed for one project session.
    virtual unsigned Speakers() const { return 2; }
    // Submit one complete snapshot. Missing voice IDs have been stopped.
    // Output stays valid until the next submission.
    virtual ProjectFrame& Frame()=0;
    virtual bool Submit()=0;
    // A live output thread can see new controls before the end of the
    // game frame. Staging never advances playback or delivers callbacks.
    virtual bool Streaming() const { return false; }
    virtual bool Stage() { return false; }
};
} // namespace Moho::audio
