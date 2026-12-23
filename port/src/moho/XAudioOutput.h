#pragma once
#include "MovieXAudio.h"
#include <functional>
#include <memory>
#include <string>

namespace Moho::audio {
struct XAudioBackend;

// Drive the stereo queue from the player thread. Construction does no device
// work. Open, Close and the first and last Movies references belong on the
// same thread. Release every movie voice before its final system reference.
class XAudioOutput final {
public:
    static constexpr unsigned SampleRate=48000,Channels=2,BlockFrames=512,QueueBlocks=6;
    using Render=std::function<unsigned(float* interleaved,unsigned frames)>;

    XAudioOutput();
    explicit XAudioOutput(std::unique_ptr<XAudioBackend>);
    ~XAudioOutput();
    XAudioOutput(const XAudioOutput&)=delete;
    XAudioOutput& operator=(const XAudioOutput&)=delete;

    bool Open();
    void Close();
    // Counts are in blocks. Submit copies between 1 and 512 stereo frames.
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
    // Last failure, cleared on a fresh stereo open.
    std::string Error() const;
    MovieXAudioSystem& Movies();

private:
    struct Impl;
    std::unique_ptr<Impl> m;
};
} // namespace Moho::audio
