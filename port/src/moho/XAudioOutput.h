#pragma once
#include "MovieXAudio.h"
#include <functional>
#include <memory>
#include <string>

namespace Moho::audio {
struct XAudioBackend;

// Drive the player queue from the player thread. Construction does no device
// work. Open, Close and the first and last Movies references belong on the
// same thread. Release every movie voice before its final system reference.
class XAudioOutput final {
public:
    static constexpr unsigned SampleRate=48000,Channels=2,BlockFrames=512,QueueBlocks=6;
    // The original mixes four 1024-frame blocks. Project playback runs on
    // its own device thread. Appending the entire direct-render queue here
    // put clicks about 42 ms behind the original on 48 kHz loopback.
    enum class Buffering { Direct, PCEvents, PCSpeakers };
    static constexpr unsigned MaxSpeakers=8;
    static constexpr unsigned PCMixFrames=4*1024;
    // Leave one mix block for handoff. Direct PCM and movies continue to
    // use their own six-block queues.
    static constexpr unsigned PCHandoffFrames=1024;
    static_assert((PCMixFrames+PCHandoffFrames)%BlockFrames==0);
    static constexpr unsigned PCQueueBlocks=(PCMixFrames+PCHandoffFrames)/BlockFrames;
    using Render=std::function<unsigned(float* interleaved,unsigned frames)>;

    XAudioOutput();
    explicit XAudioOutput(std::unique_ptr<XAudioBackend>);
    ~XAudioOutput();
    XAudioOutput(const XAudioOutput&)=delete;
    XAudioOutput& operator=(const XAudioOutput&)=delete;

    bool Open(Buffering buffering=Buffering::Direct);
    void Close();
    // PCSpeakers follows a 5.1 or 7.1 master. All other modes use stereo.
    unsigned Speakers() const;
    // Counts are in blocks. Submit copies 1 to 512 frames of Speakers() floats.
    unsigned Queued() const;
    unsigned Writable() const;
    bool Submit(const float* interleaved,unsigned frames);
    // Request at most the initially free blocks, each cleared for mixing.
    // Zero returned frames means try later. A paused pump leaves the mix alone.
    bool Pump(const Render&);
    bool Pause(bool);
    // Drop pending samples. The next Pump or Submit starts a new voice.
    bool Stop();
    bool SetRate(unsigned sampleRate);
    // Last failure, cleared on a fresh open.
    std::string Error() const;
    MovieXAudioSystem& Movies();

private:
    struct Impl;
    std::unique_ptr<Impl> m;
};
} // namespace Moho::audio
