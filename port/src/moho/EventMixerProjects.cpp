#include "EventMixerImpl.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace Moho::audio {
namespace {
ProjectFrame::Vector Vector(const gpg::Vector3& v) { return {v.x,v.y,v.z}; }

template<size_t N>
bool Name(char (&out)[N],const std::string& text) {
    if (text.empty() || text.size()>=N || text.find('\0')!=std::string::npos) return false;
    std::memcpy(out,text.c_str(),text.size()+1);
    return true;
}
}

bool EventMixer::OpenProjects(const std::filesystem::path& projects,std::unique_ptr<ProjectPlayback> backend) {
    if (data && data->connection) { error="Disconnect before changing audio projects";return false; }
    if (!backend) { error="No event renderer";return false; }
    auto candidate=std::make_shared<Data>();
    candidate->outputSpeakers=backend->Speakers();
    if (!ProjectFrame::Supported(candidate->outputSpeakers)) {
        error="Unsupported speaker configuration";
        return false;
    }
    candidate->playback=std::move(backend);
    if (!candidate->Add(projects/"SC2.fev",projects,error) ||
        !candidate->Add(projects/"SC2_DLC1.fev",projects,error)) return false;
    if (!candidate->Find("master") || candidate->categories.size()>ProjectFrame::buses) {
        error="Unsupported project categories";
        return false;
    }
    for (const auto& project:candidate->projects) for (const auto& e:project.Events()) {
        if (e.path.empty() || e.path.size()>=sizeof(ProjectFrame::Voice::path) ||
            e.parameters.size()>ProjectFrame::controls) {
            error="Unsupported event layout";
            return false;
        }
    }
    data=std::move(candidate);
    error.clear();
    return true;
}

bool EventMixer::PublishProjectControls() {
    if (!data || !data->playback || data->failed) return false;
    if (!data->SubmitBlock()) return false;
    data->buffered=0;
    data->Collect();
    return true;
}

bool EventMixer::Data::SubmitBlock(bool stageOnly) {
    auto& frame=playback->Frame();
    auto& req=frame.input;
    req.reverb=reverb;
    static constexpr float defaults[4]={-3.f,75.f,20.f,0.f};
    const auto& levels=connection?connection->compressor:defaults;
    std::copy_n(levels,4,req.compressor);
    req.listener=Vector(listener);
    req.up=Vector(up);
    req.forward=Vector(forward);
    req.busCount=0;
    for (const auto& bus:buses) {
        if (req.busCount>=ProjectFrame::buses) return false;
        auto& out=req.bus[req.busCount++];
        if (!Name(out.path,bus.path)) return false;
        out.volume=bus.volume;
        if (connection && &bus==duck) out.volume*=connection->gain.load();
        out.muted=bus.mute;
    }
    std::array<std::shared_ptr<Instance>,channelLimit> active;
    std::array<unsigned,channelLimit> ids{};
    req.voiceCount=0;
    for (const auto& e:instances) if (e->playing) {
        if (req.voiceCount>=channelLimit) return false;
        auto& out=req.voice[req.voiceCount];
        active[req.voiceCount]=e;
        ids[req.voiceCount++]=e->playbackId;
        if (!Name(out.path,e->info.path)) return false;
        out.id=e->playbackId;
        out.release=e->fade.release;
        out.located=e->located && e->info.Is3D();
        out.position=Vector(e->position);
        out.volume=e->volume;
        out.count=unsigned(e->controls.size());
        for (unsigned i=0;i<out.count;++i) {
            const auto& item=e->controls[i];
            out.params[i]={item.revision,item.reset,item.value};
        }
    }
    if (stageOnly) return playback->Stage();
    const auto count=req.voiceCount;
    if (!playback->Submit()) return false;
    playingChannels=std::min(frame.output.channels,channelLimit);
    for (unsigned i=0;i<count;++i) {
        const auto& e=active[i];
        // A completion callback can replay a handle in the same block.
        if (!e->playing || e->playbackId!=ids[i]) continue;
        auto state=frame.output.state[i];
        if (state==ProjectFrame::Playing) continue;
        if (state==ProjectFrame::Rejected) ++stats.rejected;
        else if (state!=ProjectFrame::Finished) ++stats.readErrors;
        e->Stop(true);
    }
    buffered=ProjectFrame::frames;
    return true;
}

unsigned EventMixer::Data::RenderProjects(float* out,unsigned frames) {
    // The regular output queue requests 512 frames. A movie or a test can
    // ask for a shorter interval. Carry the rest of this block forward.
    const auto* master=Find("master");
    unsigned filled=0;
    while (filled<frames && !failed) {
        if (!buffered && !SubmitBlock()) {
            failed=true;
            playingChannels=0;
            ++stats.readErrors;
            for (auto& e:instances) if (e->playing) e->Stop(true);
            break;
        }
        const auto n=std::min(frames-filled,buffered);
        // Some stock DSPs leave a tiny nonzero bias even at zero gain.
        // Keep advancing voices, but preserve the exact silence of Render's
        // cleared buffer at master mute, including a partially consumed block.
        if (master && !master->mute && master->volume>0) {
            auto samples=playback->Frame().output.samples+outputSpeakers*(ProjectFrame::frames-buffered);
            for (unsigned i=0;i<outputSpeakers*n;++i)
                out[size_t(filled)*outputSpeakers+i]=std::isfinite(samples[i])?std::clamp(samples[i],-1.f,1.f):0;
        }
        filled+=n;
        buffered-=n;
    }
    Collect();
    return frames;
}
} // namespace Moho::audio
