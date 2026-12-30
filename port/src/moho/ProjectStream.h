#pragma once
#include "ProjectPlayback.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>

namespace Moho::audio {

// The game owns event handles and their callbacks. The device thread sees
// only a copy of the current controls and the private project renderer.
// In particular, a blocking Submit must not hold up the game thread.
class ProjectStream final : public ProjectPlayback {
    struct Completion { uint32_t id; ProjectFrame::Status state; };
    std::unique_ptr<ProjectPlayback> renderer;
    const unsigned speakers;
    ProjectFrame front{};
    std::mutex guard;
    ProjectFrame::Request active{};
    std::array<Completion,ProjectFrame::voices> completed{};
    unsigned count=0,channels=0;
    bool muted=false,failed=false,direct=false;
    bool preserveTail=false; // game thread, sampled when publishing controls

    void Finish(uint32_t id,ProjectFrame::Status state) {
        // A stop or replacement can arrive while this block is rendering.
        // Never retire the replacement or replay a completed one-shot while
        // the game is busy loading. Each completion removes one active ID.
        auto end=active.voice+active.voiceCount;
        auto slot=std::find_if(active.voice,end,[id](const auto& v) { return v.id==id; });
        if (slot==end) return;
        completed[count++]={id,state};
        std::move(slot+1,end,slot);
        --active.voiceCount;
    }

public:
    explicit ProjectStream(std::unique_ptr<ProjectPlayback> target)
        :renderer(std::move(target)),speakers(renderer->Speakers()) {}

    unsigned Speakers() const override { return speakers; }
    ProjectFrame& Frame() override { return direct?renderer->Frame():front; }
    // After joining the device thread, the device-free fallback can use
    // the same renderer synchronously without losing its playback position.
    void ResumeDirect() { direct=true; }
    // When the PC window is minimized, the project mutes its sources but
    // its reverb can still decay. Keep an explicit zero volume silent.
    void PreserveMuteTail(bool value) { preserveTail=value; }

    // Game thread. Report completions against the submitted IDs. The
    // regular mixer handles the corresponding callbacks after we return.
    bool Submit() override { return direct?renderer->Submit():Publish(false); }
    bool Streaming() const override { return !direct; }
    bool Stage() override { return !direct && Publish(true); }
private:
    bool Publish(bool stageOnly) {
        auto& req=front.input;
        if (req.voiceCount>ProjectFrame::voices || req.busCount>ProjectFrame::buses) return false;
        std::lock_guard lock(guard);
        if (failed) return false;
        // A new UI cue can arrive while a one-shot completion is waiting
        // for the game thread. Retain that receipt and omit the old voice
        // from playback until Submit consumes it. Replaced IDs can expire.
        std::array<Completion,ProjectFrame::voices> pending;
        unsigned kept=0;
        if (!stageOnly) front.output.channels=channels;
        active=req;
        active.voiceCount=0;
        for (unsigned i=0;i<req.voiceCount;++i) {
            const auto& voice=req.voice[i];
            auto end=completed.begin()+count;
            auto it=std::find_if(completed.begin(),end,[&](const Completion& c) {return c.id==voice.id;});
            if (it==end) {
                if (!stageOnly) front.output.state[i]=ProjectFrame::Playing;
                if (active.voiceCount!=i) active.voice[active.voiceCount]=voice;
                ++active.voiceCount;
            } else if (stageOnly) pending[kept++]=*it;
            else front.output.state[i]=it->state;
        }
        if (kept) std::copy_n(pending.begin(),kept,completed.begin());
        count=kept;
        muted=false;
        for (unsigned i=0;i<req.busCount;++i) {
            const auto& bus=req.bus[i];
            if (!std::strncmp(bus.path,"master",sizeof(bus.path))) {
                muted=!(bus.volume>0) || (bus.muted && !preserveTail);
                break;
            }
        }
        return true;
    }

public:
    // Single device thread. A silent master still advances every event.
    unsigned Render(float* dst,unsigned frames) {
        if (!dst || frames!=ProjectFrame::frames) return 0;
        auto& frame=renderer->Frame();
        bool silence;
        {
            std::lock_guard lock(guard);
            if (failed) return 0;
            frame.input=active;
            silence=muted;
        }
        const bool ok=renderer->Submit();
        {
            std::lock_guard lock(guard);
            if (!ok) { failed=true;return 0; }
            channels=frame.output.channels;
            for (unsigned i=0;i<frame.input.voiceCount;++i) {
                auto state=frame.output.state[i];
                if (state!=ProjectFrame::Playing) Finish(frame.input.voice[i].id,state);
            }
        }
        auto samples=frame.output.samples;
        for (unsigned i=0;i<frames*speakers;++i)
            dst[i]=!silence && std::isfinite(samples[i])?std::clamp(samples[i],-1.f,1.f):0.f;
        return frames;
    }
};
} // namespace Moho::audio
