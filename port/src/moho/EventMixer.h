#pragma once
#include "AudioMixer.h"
#include <filesystem>
#include <memory>
#include <string>

namespace Moho::audio {

class ProjectPlayback;

// Event playback and the output device are separate. Render can drive an
// XAudioOutput pump, or a caller-owned PCM buffer in a device-free session.
class EventMixer final : public Mixer {
public:
    struct Statistics {
        unsigned projects=0,banks=0,waves=0,events=0,references=0;
        uint64_t lookups=0,missing=0,starts=0,completed=0,readErrors=0;
        size_t retained=0;
        uint64_t virtualFrames=0,rejected=0;
    };

    EventMixer();
    ~EventMixer() override;
    EventMixer(const EventMixer&)=delete;
    EventMixer& operator=(const EventMixer&)=delete;

    // Both directories are explicit. No user profile or global paths are used.
    bool Open(const std::filesystem::path& projects,const std::filesystem::path& banks,bool dlc);
    // The external renderer owns the game banks. The native player still
    // owns event names, handles, voice admission and the output device.
    bool OpenProjects(const std::filesystem::path& projects,std::unique_ptr<ProjectPlayback>);
    // Exchange event controls and notifications on the owning game thread.
    // Only use with a live ProjectStream, instead of a buffered Render call.
    bool PublishProjectControls();
    bool Connect();
    void Disconnect();
    const std::string& Error() const { return error; }
    Statistics Stats() const;
    unsigned Render(float* stereo,unsigned frames);
    // Set the channel count at a block boundary. An external renderer
    // fixes its own layout when it connects. Reject a mismatched output
    // width before touching the caller's buffer or advancing any voice.
    bool SetNativeSpeakers(unsigned speakers);
    unsigned Speakers() const;
    unsigned RenderInterleaved(float* out,unsigned frames,unsigned speakers);

    Category* FindCategory(const char*) override;
    int CategoryCount() override;
    Category* GetCategory(int) override;
    Music* GetMusic() override { return nullptr; }
    bool FindReverb(const char*,Reverb&) override;
    void SetReverb(const Reverb&) override;
    int GetEvent(const char*,unsigned,Event*&) override;
    void SetListener(int,const gpg::Vector3*,const gpg::Vector3*,
                     const gpg::Vector3*,const gpg::Vector3*) override;
    void Update() override;
    int ChannelsPlaying() override;

private:
    struct Data;
    std::shared_ptr<Data> data;
    std::string error;
};
} // namespace Moho::audio
