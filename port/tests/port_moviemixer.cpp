#include "CommandLine.h"
#include "MovieMixer.h"
#include "moviemixer_fixture.h"
#include <algorithm>
#include <chrono>
#include <thread>

namespace moviemixer {
using namespace Moho;
struct Device final : audio::MovieOutput {
    Stream stream;
    Channel channel;
    Group group;
    bool Available() override { return moviemixer::Available(); }
    bool Create(unsigned mode,const Format& f,MovieMixer&,Stream*& out) override {
        if (!moviemixer::Create(mode,f.length,f.channels,f.frequency,f.sampleFormat,f.decodeSamples))
            return false;
        out=&stream;
        return true;
    }
    void Pause(Channel* ch,bool paused) override { Check(!ch || ch==&channel);moviemixer::Pause(ch!=nullptr,paused); }
    void SetCallback(Channel& ch,MovieMixer&) override { Check(&ch==&channel); Event('K'); }
    bool IsVirtual(Channel& ch) override { Check(&ch==&channel); return moviemixer::IsVirtual(); }
    bool Play(Stream& s,int index,bool paused,Channel*& out) override {
        Check(&s==&stream);
        if (!moviemixer::Play(index,paused)) return false;
        out=&channel;
        return true;
    }
    Group* FindGroup(const char* name) override {
        return Category(name) && moviemixer::Group()?&group:nullptr;
    }
    void SetGroup(Channel& c,Group& g) override { Check(&c==&channel && &g==&group);Event('S'); }
    void GetMix(Channel& c,Mix& mix) override { Check(&c==&channel);moviemixer::Mix(mix.data()); }
    bool SetMix(Channel& c,const Mix& mix) override { Check(&c==&channel);return Set(mix.data()); }
    void Stop(Channel& c) override { Check(&c==&channel);Event('X'); }
    void Release(Stream& s) override { Check(&s==&stream);Event('D'); }
    void Log(const char* text) override { moviemixer::Log(text); }
};
struct Manual final : MovieAudioPump {
    std::function<void()> step;
    bool Start(int priority,unsigned delay,std::function<void()> tick) override {
        Check(priority==1 && delay==10);
        step=std::move(tick);
        return mode!=14;
    }
    void Stop() override { step={}; }
};
struct Native {
    Device host;
    const char* args[10]{};
    CommandLine options{Args(args),args};
    Manual* manual=new Manual;
    std::unique_ptr<MovieMixer> mixer=MovieMixer::Create(mode!=13,&host,&options,std::unique_ptr<Manual>(manual));
    bool Ready() { return bool(mixer); }
    void SetRate(U rate) { mixer->SetRate(rate); }
    void Bind(bool set) { mixer->SetCallback(set ? Samples : nullptr,set ? &pass : nullptr); }
    void Start() { mixer->Start(); }
    void Stop() { mixer->Stop(); }
    void Reset() { mixer->Reset(); }
    void Read(void* dst,U bytes) { Check(!mixer->StreamCallback(dst,bytes)); }
    void Virtual(int type,int value) { Check(!mixer->ChannelCallback(type,value)); }
    void Tick() { manual->step(); }
    int Buffered() { return mixer->Buffered(); }
};
// A producer lapping the reader twice with a small write position would make
// the original signed offset negative. Exercise only the bounded path here.
static void CheckBounds() {
    auto* manual=new Manual;
    auto mixer=MovieMixer::Create(true,nullptr,nullptr,std::unique_ptr<Manual>(manual));
    mixer->SetRate(48000);
    mixer->SetCallback([](void*,unsigned channels,float*const* planes,unsigned count) {
        Check(channels==2 && count==2048);
        std::fill_n(planes[0],count,.5f);
        std::fill_n(planes[1],count,-.5f);
        return count;
    },nullptr);
    mixer->Start();
    for (int i=0;i<129;++i) manual->step();
    std::int16_t block[4]{};
    mixer->StreamCallback(block,sizeof block);
    Check(mixer->Buffered()==16382);
    Check(block[0]==16383 && block[1]==-16383 && block[2]==16383 && block[3]==-16383);

    std::atomic<unsigned> visits{0};
    auto thread=MovieAudioPump::Create();
    Check(thread->Start(1,10,[&]{ ++visits; }));
    for (unsigned i=0;i<1000 && visits<2;++i) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    thread->Stop();
    Check(visits>=2);
}
} // namespace moviemixer
int main(int argc,char** argv) {
    moviemixer::CheckBounds();
    return moviemixer::Run<moviemixer::Native>(argc,argv);
}
