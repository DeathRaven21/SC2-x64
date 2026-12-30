// The renderer interface must work with arbitrary caller block sizes and
// recover safely if an optional backend disappears during a match.
#include "../src/moho/EventMixer.h"
#include "../src/moho/ProjectPlayback.h"
#include "../src/moho/ProjectStream.h"
#include <chrono>
#include <functional>
#include <future>
#include "../src/moho/AudioEvent.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>

namespace {
using namespace Moho::audio;

void require(bool ok,const char* error) {
    if (!ok) throw std::runtime_error(error);
}

struct Fixture final : ProjectPlayback {
    ProjectFrame frame{};
    unsigned blocks=0,speakers=2;
    unsigned Speakers() const override { return speakers; }
    bool fail=false;
    std::function<void()> onSubmit;
    ProjectFrame::Status result=ProjectFrame::Playing;
    ProjectFrame& Frame() override { return frame; }
    bool Submit() override {
        ++blocks;
        if (onSubmit) onSubmit();
        if (fail) return false;
        auto& out=frame.output;
        out.channels=frame.input.voiceCount;
        std::fill_n(out.state,out.channels,result);
        for (unsigned i=0;i<ProjectFrame::frames;++i) {
            const auto frameNumber=(blocks-1)*512+i;
            if (speakers==2) {
                out.samples[i*2]=float(frameNumber)/4096.f;
                out.samples[i*2+1]=-out.samples[i*2];
            } else {
                for (unsigned channel=0;channel<speakers;++channel)
                    out.samples[i*speakers+channel]=float(frameNumber*8+channel+1)/16384.f;
            }
        }
        return true;
    }
};
unsigned completions=0;
void finished(Event*,unsigned type,unsigned id) {
    require(type==4 && id==9,"completion callback");
    ++completions;
}
void layout(const std::filesystem::path& projects,unsigned width) {
    EventMixer mixer;
    auto player=std::make_unique<Fixture>();
    auto& fake=*player;
    fake.speakers=width;
    const bool ok=mixer.OpenProjects(projects,std::move(player));
    if (width!=6 && width!=8) {
        require(!ok,"unsupported layout accepted");
        return;
    }
    require(ok && mixer.Speakers()==width,"open speaker layout");
    std::array<float,8*1024+1> out;
    out.fill(3);
    require(!mixer.Render(out.data(),1) && !mixer.RenderInterleaved(out.data(),1,16) &&
            out[0]==3 && fake.blocks==0,"reject mismatched output buffer");
    unsigned offset=0;
    for (unsigned count:{1u,511u,13u,777u}) {
        out.fill(3);
        require(mixer.RenderInterleaved(out.data(),count,width)==count && out[count*width]==3,
                "multichannel block guard");
        for (unsigned i=0;i<count;++i)
            for (unsigned ch=0;ch<width;++ch)
                require(out[i*width+ch]==float((offset+i)*8+ch+1)/16384.f,
                        "partial multichannel block");
        offset+=count;
    }
    require(fake.blocks==3,"multichannel block count");
    auto* master=mixer.FindCategory("master");
    require(master!=nullptr,"master volume");
    master->Mute(true);
    out.fill(3);
    require(mixer.RenderInterleaved(out.data(),111,width)==111 && out[111*width]==3 &&
            std::all_of(out.begin(),out.begin()+111*width,[](float v){return v==0;}),
            "mute buffered channels");
    master->Mute(false);
    fake.fail=true;
    out.fill(3);
    require(mixer.RenderInterleaved(out.data(),512,width)==512 && out[512*width]==3 &&
            std::all_of(out.begin()+(1536-offset-111)*width,out.begin()+512*width,
                        [](float v){return v==0;}) && mixer.Stats().readErrors==1,
            "failed multichannel renderer");
}
void release(const std::filesystem::path& projects) {
    EventMixer mixer;
    auto owned=std::make_unique<Fixture>();
    auto& server=*owned;
    if (!mixer.OpenProjects(projects,std::move(owned))) throw std::runtime_error(mixer.Error());
    require(!mixer.SetNativeSpeakers(6) && mixer.Speakers()==2,"renderer owns its layout");
    Event* event=nullptr;
    const char* bridge="SC2/SC2/Environments/SC2_CA_U01/snd_SC2_CA_U01_Bridge";
    require(!mixer.GetEvent(bridge,0,event) && event,"bridge event");
    auto lease=event->Retain();
    std::array<float,1024> block;
    const auto& input=server.frame.input;
    const auto& voice=input.voice[0];
    auto render=[&] { require(mixer.Render(block.data(),512)==512,"release block"); };
    event->Start();
    render();
    const auto id=voice.id;
    require(input.voiceCount==1 && id && !voice.release,"initial state");
    event->Stop(false);
    render();
    require((event->State()&16) && input.voiceCount==1 && voice.id==id && voice.release,
            "authored tail requested");
    event->Stop(false);
    render();
    require(voice.id==id && voice.release && !mixer.Stats().completed,"sustained tail");
    server.result=ProjectFrame::Finished;
    render();
    require(!(event->State()&16) && mixer.Stats().completed==1,"release finished");
    server.result=ProjectFrame::Playing;
    event->Start();
    render();
    require(input.voiceCount==1 && voice.id!=id && !voice.release,"clear tail on restart");
    event->Stop(true);
    render();
    require(!input.voiceCount && mixer.Stats().completed==2,"immediate stop bypasses fade");
    std::puts("Project fade, restart and immediate stop passed");
}

void live(const std::filesystem::path& projects) {
    auto engine=std::make_unique<Fixture>();
    auto& fixture=*engine;
    auto owned=std::make_unique<ProjectStream>(std::move(engine));
    auto& stream=*owned;
    EventMixer mixer;
    if (!mixer.OpenProjects(projects,std::move(owned))) throw std::runtime_error(mixer.Error());
    Event* cue=nullptr;
    require(!mixer.GetEvent("SC2/SC2/Interface/Research/snd_UI_Research_Buy_Unit",0,cue) && cue,
            "research event");
    auto lease=cue->Retain();
    auto before=completions;
    auto publish=[&] { require(mixer.PublishProjectControls(),"stream publication"); };
    std::array<float,ProjectFrame::frames*2> buffer{};
    auto render=[&] { return stream.Render(buffer.data(),ProjectFrame::frames); };
    cue->SetCallback(finished,9);
    cue->Start();
    // Simulate missing the whole render frame while the UI loads textures.
    fixture.result=ProjectFrame::Finished;
    require(render()==512 && fixture.frame.input.voiceCount==1,"start one-shot before next frame");
    const auto first=fixture.frame.input.voice[0].id;
    Event* other=nullptr;
    require(!mixer.GetEvent("SC2/SC2/Interface/Research/snd_UI_Research_Rollover",0,other) &&
            other,"rollover event");
    auto retained=other->Retain();
    other->Start();
    require(render()==512 && fixture.frame.input.voiceCount==1 &&
            fixture.frame.input.voice[0].id!=first,"stage another cue without replaying its predecessor");
    for (unsigned i=0;i<12;++i)
        require(render()==512 && !fixture.frame.input.voiceCount,"do not replay during slow frame");
    require(completions==before,"completion before foreground update");
    publish();
    publish();
    require(completions==before+1 && cue->State()==1 && other->State()==1,
            "consume staged completions on foreground only");

    // The game must be able to replace the event during a slow hardware
    // block. The earlier completion may not interrupt the new event.
    cue->Start();
    publish();
    std::promise<void> entered,proceed;
    auto ready=entered.get_future(),go=proceed.get_future();
    bool unblocked=false;
    fixture.onSubmit=[&] {
        entered.set_value();
        unblocked=go.wait_for(std::chrono::seconds(5))==std::future_status::ready;
    };
    auto block=std::async(std::launch::async,render);
    require(ready.wait_for(std::chrono::seconds(5))==std::future_status::ready,"start output");
    cue->SetCallback(finished,9);
    cue->Start();
    publish();
    proceed.set_value();
    require(block.get()==512 && unblocked,"control publication waited on renderer");
    fixture.onSubmit={};
    auto old=fixture.frame.input.voice[0].id;
    publish();
    require(completions==before+1 && cue->State()==17,"ignore obsolete completion");
    auto* master=mixer.FindCategory("master");
    require(master,"master category");
    master->Mute(true);
    publish();
    require(render()==512 && fixture.frame.input.voiceCount==1 &&
            fixture.frame.input.voice[0].id!=old,"replacement voice");
    require(std::all_of(buffer.begin(),buffer.end(),[](float v){return v==0;}),"stream master mute");
    publish();
    require(completions==before+2 && cue->State()==1,"muted clock advances");
    stream.PreserveMuteTail(true);
    publish();
    require(render()==512 && buffer[0]>0,"minimize lets the project finish its reverb");
    auto& input=fixture.frame.input;
    require(std::any_of(input.bus,input.bus+input.busCount,[](const auto& bus) {
        return !std::strcmp(bus.path,"master") && bus.muted;
    }),"the master category stays muted during the tail");
    master->SetVolume(0);
    publish();
    require(render()==512 && std::all_of(buffer.begin(),buffer.end(),[](float v){return v==0;}),
            "explicit zero volume suppresses the tail");
    master->SetVolume(1);
    stream.PreserveMuteTail(false);
    master->Mute(false);
    cue->Start();
    publish();
    fixture.fail=true;
    require(!render() && !mixer.PublishProjectControls(),"propagate device failure");
    stream.ResumeDirect();
    require(mixer.Render(buffer.data(),512)==512 && mixer.Stats().readErrors==1 &&
            std::all_of(buffer.begin(),buffer.end(),[](float v){return v==0;}),"device loss fallback");
    std::puts("Project stream completions, restart, mute, failure passed");
}

void test(const std::filesystem::path& projects) {
    auto owned=std::make_unique<Fixture>();
    auto& fixture=*owned;
    const auto& input=fixture.frame.input;
    EventMixer mixer;
    if (!mixer.OpenProjects(projects,std::move(owned))) throw std::runtime_error(mixer.Error());
    const char* name="SC2/SC2/Buildings/CYBRAN/UCB0001/snd_UCB0001_landfactory_Construct_Loop";
    Event* event=nullptr;
    require(!mixer.GetEvent(name,0,event) && event,"factory event");
    auto lease=event->Retain();
    auto* control=event->GetParameter("SCREENPOS");
    require(control,"factory parameter");
    control->Set(-1);
    event->SetPosition({5,6,7});
    event->SetVolume(.4f);
    event->SetCallback(finished,9);
    event->Start();
    std::array<float,2048> stereo;
    unsigned offset=0;
    for (auto count:{5u,399u,177u,443u}) {
        stereo.fill(12.f);
        require(mixer.Render(stereo.data(),count)==count && stereo[2*count]==12.f,"block guard");
        for (unsigned i=0;i<count;++i) {
            auto sample=float(offset+i)/4096.f;
            require(stereo[2*i]==sample && stereo[2*i+1]==-sample,"partial stereo block");
        }
        offset+=count;
    }
    const auto& voice=input.voice[0];
    require(fixture.blocks==2 && input.voiceCount==1 && input.busCount==67 && voice.id &&
            voice.located && voice.position.x==5 && voice.position.y==6 && voice.position.z==7 &&
            voice.volume==.4f && !std::strcmp(voice.path,name),"request snapshot");
    require(std::any_of(voice.params,voice.params+voice.count,[](auto& p) {
        return p.change && p.value==-1 && !p.reset;
    }),"parameter value");
    auto id=voice.id;
    control->Reset();
    event->Start();
    require(completions==1,"restart completion");
    mixer.Render(stereo.data(),512);
    require(voice.id!=id && input.voiceCount==1,"restart identity");
    require(std::any_of(voice.params,voice.params+voice.count,[](auto& p) {
        return p.change>1 && p.reset;
    }),"reset notification");
    fixture.result=ProjectFrame::Finished;
    mixer.Render(stereo.data(),512);
    require(!(event->State()&16) && mixer.Stats().completed==2,"natural completion");
    event->Start();
    fixture.result=ProjectFrame::Rejected;
    mixer.Render(stereo.data(),512);
    require(!(event->State()&16) && mixer.Stats().rejected==1 && !mixer.Stats().readErrors,
            "instance rejection");
    event->SetCallback(finished,9);
    event->Start();
    fixture.fail=true;
    for (int n=0;n<2;++n) {
        stereo.fill(1);
        mixer.Render(stereo.data(),1024);
        require(std::all_of(stereo.begin(),stereo.end(),[](float v) { return !v; }),"failed renderer silence");
    }
    require(completions==2 && mixer.Stats().readErrors==1 && !mixer.ChannelsPlaying() &&
            fixture.blocks==6 && !(event->State()&16),"failed renderer cleanup");
    event->Start();
    require(!(event->State()&16) && mixer.Stats().completed==mixer.Stats().starts,"disabled renderer");
    std::puts("Project blocks, controls, restart, completion, rejection and failure passed");
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    try {
        test(argv[1]);
        release(argv[1]);
        live(argv[1]);
        for (auto width:{0u,1u,3u,6u,8u,9u}) layout(argv[1],width);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Project frame check failed %s\n",e.what());
        return 1;
    }
}
