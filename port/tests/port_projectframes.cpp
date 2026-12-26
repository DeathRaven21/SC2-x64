// The renderer interface must work with arbitrary caller block sizes and
// recover safely if an optional backend disappears during a match.
#include "../src/moho/EventMixer.h"
#include "../src/moho/ProjectPlayback.h"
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
    unsigned blocks=0;
    bool fail=false;
    ProjectFrame::Status result=ProjectFrame::Playing;
    ProjectFrame& Frame() override { return frame; }
    bool Submit() override {
        ++blocks;
        if (fail) return false;
        auto& out=frame.output;
        out.channels=frame.input.voiceCount;
        std::fill_n(out.state,out.channels,result);
        for (unsigned i=0;i<ProjectFrame::frames;++i) {
            out.samples[i*2]=float((blocks-1)*512+i)/4096.f;
            out.samples[i*2+1]=-out.samples[i*2];
        }
        return true;
    }
};
unsigned completions=0;
void finished(Event*,unsigned type,unsigned id) {
    require(type==4 && id==9,"completion callback");
    ++completions;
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
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Project frame check failed %s\n",e.what());
        return 1;
    }
}
