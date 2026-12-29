#include "XAudioOutput.h"
#include "XAudioBackend.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <thread>
#include <cstring>
#include <stdexcept>
#include <utility>
#include <vector>

namespace audioout {
using namespace Moho;
using Backend=audio::XAudioBackend;
using Output=audio::XAudioOutput;
using Code=Backend::Code;
constexpr Code failure=-17;

void Check(bool ok,const char* detail) {
    if (!ok) throw std::runtime_error(detail);
}

enum class Fault { None,Init,Master,NoChannels,Voice,MissingVoice,Start,Stop,Flush,Submit,Rate,Matrix };
struct Trace {
    unsigned opens=0,releases=0,created=0,destroyed=0,retired=0;
    bool clean=true;
};

// Submitted buffers remain borrowed until an explicit completion or voice
// destruction. A flush deliberately leaves them live to verify teardown.
struct Fake final : Backend {
    struct Pending {
        const float* data;
        Completion* token;
        std::vector<float> original;
        bool Intact() const {
            return token->pending.load() && !std::memcmp(data,original.data(),original.size()*sizeof(float));
        }
    };
    struct Source final : Voice {
        Fake& host;
        Format format;
        std::vector<Pending> pending;
        std::vector<float> matrix;
        unsigned starts=0,stops=0;
        float ratio=1;
        bool running=false,immediate=false;
        Code error=0;
        Source(Fake& f,const Format& fmt):host(f),format(fmt) {
            ++host.trace.created;
            host.sources.push_back(this);
        }
        ~Source() override {
            while (!pending.empty()) Complete(0);
            ++host.trace.destroyed;
            auto& list=host.sources;
            list.erase(std::find(list.begin(),list.end(),this));
        }
        void Complete(unsigned i) {
            auto& block=pending.at(i);
            if (!block.Intact()) host.trace.clean=false;
            block.token->Finish();
            pending.erase(pending.begin()+i);
            ++host.trace.retired;
        }
        void Verify() const {
            for (auto& block:pending) Check(block.Intact(),"pending data changed");
        }
        Code SetMatrix(unsigned from,unsigned to,const float* values) override {
            Check(from==format.channels && to==host.channels,"matrix dimensions");
            if (host.Fail(Fault::Matrix)) return failure;
            matrix.assign(values,values+from*to);
            return 0;
        }
        Code Start() override {
            if (host.Fail(Fault::Start)) return failure;
            ++starts;
            running=true;
            return 0;
        }
        Code Stop() override {
            if (host.Fail(Fault::Stop)) return failure;
            ++stops;
            running=false;
            return 0;
        }
        Code Flush() override { return host.Fail(Fault::Flush)?failure:0; }
        Code Submit(const float* data,unsigned bytes,Completion& slot) override {
            Check(slot.pending.load() && data && bytes && !(bytes%format.blockAlign),"PCM alignment");
            if (host.Fail(Fault::Submit)) return failure;
            for (auto& other:pending) Check(data!=other.data && &slot!=other.token,"busy buffer reused");
            pending.push_back({data,&slot,std::vector<float>(data,data+bytes/sizeof(float))});
            if (immediate) Complete(unsigned(pending.size()-1));
            return 0;
        }
        Code SetRatio(float value) override {
            if (host.Fail(Fault::Rate)) return failure;
            ratio=value;
            return 0;
        }
        Code Fault() const noexcept override { return error; }
    };

    Trace& trace;
    std::vector<Source*> sources;
    audioout::Fault next=audioout::Fault::None;
    unsigned channels=2;
    bool master=false;
    Code error=0;
    explicit Fake(Trace& log):trace(log) {}
    bool Fail(audioout::Fault event) {
        if (next!=event) return false;
        next=audioout::Fault::None;
        return true;
    }
    Code Initialize(unsigned flags,unsigned processors) override {
        Check(!flags && processors==~0u && !master,"initialization flags");
        ++trace.opens;
        error=0;
        return Fail(Fault::Init)?failure:0;
    }
    Code CreateMaster(unsigned requested,unsigned rate,unsigned& actual) override {
        Check(!requested && rate==48000 && !master,"master format");
        if (Fail(Fault::Master)) return failure;
        master=true;
        actual=Fail(Fault::NoChannels)?0:channels;
        return 0;
    }
    Code CreateVoice(const Format& f,float maxRatio,std::unique_ptr<Voice>& out) override {
        Check(master && maxRatio==2.f && f.rate==48000 && f.tag==0xfffe &&
              f.sampleFormat==3 && f.bits==32 && f.validBits==32 && f.extraBytes==22 &&
              f.blockAlign==f.channels*sizeof(float) && f.bytesPerSecond==f.blockAlign*f.rate &&
              ((f.channels==2 && f.channelMask==3) || (f.channels==6 && f.channelMask==63) ||
               (f.channels==8 && f.channelMask==0x63f)),
              "source float format");
        if (Fail(Fault::Voice)) return failure;
        if (!Fail(Fault::MissingVoice)) out=std::make_unique<Source>(*this,f);
        return 0;
    }
    Code Fault() const noexcept override { return error; }
    void DestroyMaster() override {
        if (!master || !sources.empty()) trace.clean=false;
        master=false;
    }
    void Release() override {
        if (master) DestroyMaster();
        ++trace.releases;
    }
    Source& At(unsigned n) { return *sources.at(n); }
    void Balanced() {
        Check(!master && sources.empty() && trace.clean && trace.created==trace.destroyed &&
              trace.opens==trace.releases,"resources retired in order");
    }
};
struct Fixture {
    Trace trace;
    Fake* fake=new Fake(trace);
    Output out{std::unique_ptr<Backend>(fake)};
};
using Block=std::array<float,1024>;

void Stereo() {
    Fixture f;
    auto& out=f.out;
    auto& device=*f.fake;
    Check(!f.trace.opens && !out.Queued() && !out.Writable(),"inert construction");
    Check(out.Open() && out.Open() && f.trace.opens==1 && out.Writable()==6,"open once");
    auto& voice=device.At(0);
    Check(voice.format.channels==2 && voice.running && voice.starts==1,"stereo running");
    Block samples{};
    Check(!out.Submit(nullptr,512) && !out.Submit(samples.data(),0) &&
          !out.Submit(samples.data(),513) && out.Writable()==6,"invalid block rejected");
    for (unsigned i=0;i<6;++i) {
        unsigned frames=512-i;
        for (unsigned j=0;j<2*frames;++j) samples[j]=float(j+i*1024);
        Check(out.Submit(samples.data(),frames),"submit");
        auto& last=voice.pending.back();
        Check(last.data!=samples.data() && last.original.size()==2*frames &&
              !std::memcmp(last.data,samples.data(),2*frames*sizeof(float)),"owned stereo copy");
        samples.fill(0);
        voice.Verify();
    }
    unsigned calls=0;
    auto render=[&](float* data,unsigned frames) {
        Check(frames==512 && std::all_of(data,data+frames*2,[](float x){return x==0;}),
              "clean stereo render block");
        std::fill_n(data,2*frames,float(++calls));
        return frames;
    };
    Check(out.Queued()==6 && !out.Writable() && !out.Submit(samples.data(),1) &&
          out.Pump(render) && !calls,"full queue");
    Check(out.Pause(true) && out.Pause(true) && !voice.running && voice.stops==1 &&
          out.Queued()==6 && !out.Writable() && out.Pump(render) && !calls &&
          !out.Submit(samples.data(),1),"paused queue retained");
    Check(out.SetRate(24000) && voice.ratio==.5f && out.SetRate(96000) && voice.ratio==2.f &&
          !out.SetRate(0) && !out.SetRate(46) && !out.SetRate(96001) && voice.ratio==2.f,"rate limits");
    Check(out.Pause(false) && out.Pause(false) && voice.running && voice.starts==2,"resumed once");
    auto* released=voice.pending[2].data;
    voice.Complete(2);
    Check(out.Queued()==5 && out.Writable()==1 && out.Pump(render) && calls==1 &&
          voice.pending.back().data==released,"out of order completion");
    voice.Verify();
    while (!voice.pending.empty()) voice.Complete(0);
    calls=0;
    Check(out.Pump([&](float* data,unsigned frames) {
        render(data,frames);
        return calls==1?512u:calls==2?37u:0u;
    }) && calls==3 && out.Queued()==2 && voice.pending[1].original.size()==74,"short render");
    Check(out.Pump(render) && calls==7 && out.Queued()==6 && voice.starts==2,"refill after drain");
    Check(out.Stop() && out.Stop() && out.Queued()==0 && out.Writable()==6 &&
          device.sources.empty() && f.trace.clean,"stop fences outstanding data");
    Check(out.SetRate(24000) && out.Submit(samples.data(),1),"restart after stop");
    auto& next=device.At(0);
    Check(next.ratio==.5f && next.running && next.pending.size()==1,"restarted speed");
    next.Complete(0);
    next.immediate=true;
    calls=0;
    Check(out.Pump(render) && calls==6 && !out.Queued(),"bounded immediate completions");
    Check(!out.Pump({}) && !out.Pump([](float*,unsigned size){ return size+1; }) &&
          !out.Queued(),"invalid renderer rejected");
    out.Close();
    out.Close();
    device.Balanced();
    std::printf("stereo six slots pause rate restart underrun and %u completions\n",f.trace.retired);
}

void GameEvents() {
    Fixture f;
    auto& out=f.out;
    constexpr unsigned n=Output::PCQueueBlocks;
    static_assert(Output::PCMixFrames==4096 && n*Output::BlockFrames==5120);
    static_assert(Output::QueueBlocks*Output::BlockFrames==3072);
    auto mode=Output::Buffering::PCEvents;
    Check(out.Open(mode) && out.Open(mode) && out.Writable()==n,"PC event queue size");
    Check(!out.Open() && out.Writable()==n,"live queue cannot change size");
    unsigned rendered=0;
    auto render=[&](float* data,unsigned frames) {
        std::fill_n(data,frames*2,float(++rendered));
        return frames;
    };
    Check(out.Pump(render) && out.Queued()==n && rendered==n && !out.Writable(),
          "PC event queue filled once");
    auto& voice=f.fake->At(0);
    Check(voice.pending.size()==n && voice.pending.back().original[0]==float(n),"last PC event block");
    voice.Complete(n-1);
    voice.Complete(1);
    Check(out.Writable()==2 && out.Pump(render) && rendered==n+2,"recycle PC event slots");
    voice.Verify();
    Check(out.Pause(true) && out.Pump(render) && rendered==n+2 && out.Pause(false),"hold event mix");
    Check(out.Stop() && !out.Queued() && out.Writable()==n && f.trace.clean,"flush PC event mix");
    Check(out.Pump(render) && rendered==2*n+2 && out.Queued()==n,"refill after session change");
    out.Close();
    Check(out.Open() && out.Writable()==Output::QueueBlocks,"reopen using device queue alone");
    out.Close();
    f.fake->Balanced();
}

void Surround() {
    Fixture f;
    auto& out=f.out;
    for (auto master:{1u,2u,4u,6u,8u,10u}) {
        f.fake->channels=master;
        const unsigned width=(master==6 || master==8)?master:2;
        Check(out.Open(Output::Buffering::PCSpeakers) && out.Speakers()==width &&
              f.fake->At(0).format.channels==width,"match device layout");
        auto& voice=f.fake->At(0);
        auto fill=[&](float* block,unsigned frames) {
            for (unsigned i=0;i<width*frames;++i) {
                Check(block[i]==0,"fresh speaker block");
                block[i]=float(i%width+1);
            }
            return frames;
        };
        Check(out.Pump(fill) && voice.pending.size()==Output::PCQueueBlocks,"fill speaker queue");
        auto& last=voice.pending.back().original;
        Check(last.size()==width*Output::BlockFrames && last.back()==float(width),
              "last frame and speaker");
        voice.Verify();
        Check(out.Stop() && out.Speakers()==width && out.Pump(fill) &&
              f.fake->At(0).format.channels==width,"speaker layout after stop");
        out.Close();
        Check(out.Speakers()==2 && out.Open(Output::Buffering::PCEvents) && out.Speakers()==2,
              "native stereo after surround");
        out.Close();
    }
    f.fake->Balanced();
}

void Errors() {
    Output missing(std::unique_ptr<Backend>{});
    Check(!missing.Open() && !missing.Error().empty(),"missing backend stays offline");
    for (auto step:{Fault::Init,Fault::Master,Fault::NoChannels,Fault::Voice,Fault::MissingVoice,Fault::Start}) {
        Fixture f;
        f.fake->next=step;
        Check(!f.out.Open() && !f.out.Error().empty() && !f.out.Writable(),"open failure");
        f.fake->Balanced();
        Check(f.out.Open() && f.out.Error().empty(),"retry open");
        f.out.Close();
        f.fake->Balanced();
    }
    Fixture f;
    auto& device=*f.fake;
    auto& out=f.out;
    Block block{};
    Check(!out.Submit(block.data(),1) && !out.SetRate(48000) && !out.Pause(true),"closed output");
    Check(out.Open(),"open after inactive calls");
    device.next=Fault::Submit;
    Check(!out.Submit(block.data(),512) && out.Writable()==6 &&
          out.Error().find("0xffffffef")!=std::string::npos,"failed submit releases slot");
    unsigned calls=0;
    auto render=[&](float* dst,unsigned frames) {
        ++calls;
        std::fill_n(dst,frames*2,.25f);
        return frames;
    };
    device.next=Fault::Submit;
    Check(!out.Pump(render) && calls==1 && !out.Queued() && out.Pump(render) &&
          out.Queued()==6,"pump propagates submission failure");
    device.next=Fault::Rate;
    Check(!out.SetRate(24000) && device.At(0).ratio==1,"rate rejected");
    device.next=Fault::Stop;
    Check(!out.Pause(true) && device.At(0).running && out.Pause(true),"pause failure and retry");
    device.next=Fault::Start;
    Check(!out.Pause(false) && !device.At(0).running && out.Pause(false),"resume failure and retry");
    device.next=Fault::Flush;
    Check(!out.Stop() && !out.Queued() && device.sources.empty() && f.trace.clean,"failed flush fenced");
    Check(out.Submit(block.data(),1),"restart on flush failure");
    device.At(0).error=failure;
    calls=0;
    Check(!out.Pump(render) && !calls && !out.Writable() && out.Error().find("voice")!=std::string::npos,
          "async voice fault");
    Check(out.Stop() && out.Submit(block.data(),512),"recover voice");
    device.error=failure;
    Check(!out.Pump(render) && !out.Submit(block.data(),1) && !out.Writable() &&
          out.Error().find("engine")!=std::string::npos,"async engine fault");
    out.Close();
    Check(out.Open() && out.Error().empty() && out.Writable()==6,"recover engine");
    out.Close();
    device.Balanced();
    std::puts("initialize master source start submit pause flush and asynchronous faults");
}

struct ManualPump final : MovieAudioPump {
    std::function<void()> tick;
    bool allowed=true;
    bool Start(int priority,unsigned delay,std::function<void()> callback) override {
        Check(priority==2 && delay==10,"movie scheduler");
        tick=std::move(callback);
        return allowed;
    }
    void Stop() override { tick={}; }
};
struct MovieSamples {
    unsigned calls=0;
    bool gap=false;
    static std::uint32_t Read(void* context,unsigned channels,float* const* planes,unsigned frames) {
        auto& self=*static_cast<MovieSamples*>(context);
        Check(channels==6 && frames==512,"movie sample layout");
        ++self.calls;
        if (self.gap) {
            self.gap=false;
            return 0;
        }
        for (unsigned ch=0;ch<6;++ch)
            for (unsigned i=0;i<3;++i) planes[ch][i]=float(100*self.calls+10*ch+i);
        return 3;
    }
};

void Movies() {
    Fixture f;
    auto& out=f.out;
    auto& device=*f.fake;
    auto& movies=out.Movies();
    Check(!MovieXAudio::Create(movies,std::make_unique<ManualPump>()),"movie requires a reference");
    Check(out.Open() && movies.Acquire() && f.trace.opens==1,"shared master");
    auto manual=std::make_unique<ManualPump>();
    auto* pump=manual.get();
    auto movie=MovieXAudio::Create(movies,std::move(manual));
    Check(movie && device.sources.size()==2,"two voices");
    auto& voice=device.At(1);
    constexpr float h=.70710677f;
    Check(voice.running && voice.format.channels==6 &&
          voice.matrix==std::vector<float>({1,0,h,0,h,0,0,1,h,0,0,h}),"movie downmix");
    auto silence=[](const Fake::Pending& b) {
        return b.original.size()==3072 &&
               std::all_of(b.original.begin(),b.original.end(),[](float v){return v==0;});
    };
    Check(voice.pending.size()==1 && silence(voice.pending.front()),"movie primed with silence");
    MovieSamples samples;
    movie->SetCallback(MovieSamples::Read,&samples);
    movie->SetRate(24000);
    Check(voice.ratio==.5f,"movie playback ratio");
    movie->Start();
    pump->tick();
    Check(samples.calls==3 && voice.pending.size()==4 && voice.pending[1].original==
          std::vector<float>({100,110,140,150,120,130,101,111,141,151,121,131,
                              102,112,142,152,122,132}),"movie six channel order");
    voice.Complete(0);
    voice.Complete(0);
    samples.gap=true;
    pump->tick();
    pump->tick();
    // A zero-length fill still advances MovieXAudio's four-entry ring.
    // Outstanding driver buffers must survive that ring slot being rewritten.
    Check(samples.calls==6 && voice.pending.size()==4,"movie ring gap");
    voice.Verify();
    out.Close();
    Check(f.trace.releases==0 && device.master && device.sources.size()==1,"movie keeps engine alive");
    movie->Stop();
    voice.Complete(0);
    pump->tick();
    Check(samples.calls==6 && silence(voice.pending.back()),"stopped movie feeds silence");
    movie.reset();
    movies.Release();
    device.Balanced();

    device.channels=6;
    Check(movies.Acquire() && out.Open(),"movie first");
    auto failed=std::make_unique<ManualPump>();
    failed->allowed=false;
    Check(!MovieXAudio::Create(movies,std::move(failed)) && device.sources.size()==1,
          "movie scheduler failure releases source");
    movie=MovieXAudio::Create(movies,std::make_unique<ManualPump>());
    Check(movie && device.At(1).matrix.empty(),"native surround master");
    movie.reset();
    movies.Release();
    Check(device.master && out.Writable()==6,"stereo keeps engine alive");
    out.Close();
    device.Balanced();
    device.channels=2;
    Check(movies.Acquire(),"movie only");
    device.next=Fault::Matrix;
    auto errorPump=std::make_unique<ManualPump>();
    auto* check=errorPump.get();
    movie=MovieXAudio::Create(movies,std::move(errorPump));
    Check(movie && out.Error().find("matrix")!=std::string::npos,"movie matrix error reported");
    device.At(0).error=failure;
    check->tick();
    Check(device.At(0).pending.size()==1 && out.Error().find("voice")!=std::string::npos,
          "movie fault prevents refills");
    movie.reset();
    movies.Release();
    device.Balanced();
    std::puts("movie shared master matrix six channels retained ring and release ordering");
}

void Transitions() {
    Fixture f;
    auto& out=f.out;
    auto& device=*f.fake;
    Block caller{};
    Check(out.Open(),"stress open");
    std::uint32_t seed=1027;
    auto random=[&]() { seed=seed*1664525u+1013904223u;return seed; };
    for (unsigned i=0;i<4096;++i) {
        auto step=random()>>24;
        auto frames=1+((random()>>8)%512);
        caller.fill(float(i));
        if (step<20) {
            bool paused=i%2;
            if (paused) Check(out.Pause(true),"stress pause before stop");
            Check(out.Stop() && device.sources.empty(),"stress stop while pending");
            Check(out.Submit(caller.data(),frames),"stress fresh submit");
        } else if (step<50) {
            auto count=out.Queued();
            Check(out.Pause(true) && !out.Writable() && out.Queued()==count && out.Pause(false),
                  "stress pause");
        } else if (step<160 && out.Writable()) {
            if (step<80) {
                device.next=Fault::Submit;
                Check(!out.Submit(caller.data(),frames),"stress failed submit");
            }
            Check(out.Submit(caller.data(),frames),"stress submit");
        } else if (out.Queued()) {
            auto& voice=device.At(0);
            voice.Complete(random()%unsigned(voice.pending.size()));
        }
        caller.fill(-1.f);
        if (device.sources.empty()) Check(out.Submit(caller.data(),1),"stress restart");
        auto& current=device.At(0);
        current.Verify();
        Check(out.Queued()==current.pending.size() && out.Queued()+out.Writable()==6 &&
              current.running && f.trace.clean,"stress queue accounting");
    }
    out.Close();
    device.Balanced();
    std::printf("4096 queue transitions with %u completions and %u voice lifetimes\n",
                f.trace.retired,f.trace.destroyed);
}

// Opt-in hardware exercise. Only submit zeros. Neither an output capture
// nor a microphone is opened, and no per-device volume setting is changed.
void SilentDevice() {
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono_literals;
    Output out;
    auto require=[&](bool ok,const char* step) {
        if (!ok) throw std::runtime_error(std::string(step)+" "+out.Error());
    };
    require(out.Open(),"opening default device");
    auto deadline=Clock::now()+10s;
    auto wait=[&] {
        require(Clock::now()<deadline,"device playback timeout");
        std::this_thread::sleep_for(2ms);
    };
    for (int pass=0;pass<2;++pass) {
        unsigned sent=0;
        const unsigned goal=Output::SampleRate;
        auto zeros=[&](float* data,unsigned frames) {
            const unsigned count=std::min(frames,goal-sent);
            std::fill_n(data,Output::Channels*count,0.f);
            sent+=count;
            return count;
        };
        const auto start=Clock::now();
        require(out.Pump(zeros),"initial fill");
        if (pass==0) {
            require(out.Pause(true),"pause");
            // Give the current hardware processing pass time to retire.
            std::this_thread::sleep_for(45ms);
            auto held=out.Queued();
            std::this_thread::sleep_for(80ms);
            require(held && out.Queued()==held && !out.Writable(),"paused queue");
            require(out.Pause(false),"resume");
        }
        while (sent<goal || out.Queued()) {
            wait();
            require(out.Pump(zeros),"playback");
        }
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();
        require(sent==goal && ms>=800 && out.Writable()==Output::QueueBlocks &&
                out.Error().empty(),"draining stereo queue");
        require(out.Stop() && !out.Queued(),"stopping default device");
        std::printf("Silent device pass %d frames %u elapsed %lld ms pause %d drained\n",
                    pass+1,sent,static_cast<long long>(ms),pass==0);
    }
    out.Close();
}

void Lifetime() {
    Trace log;
    {
        Output out(std::make_unique<Fake>(log));
        Block samples{};
        Check(out.Open() && out.Submit(samples.data(),512),"scope submission");
    }
    Check(log.clean && log.created==1 && log.destroyed==1 && log.retired==1 &&
          log.opens==1 && log.releases==1,"automatic shutdown");
}
} // namespace audioout

int main(int argc,char** argv) {
    try {
        if (argc==2 && !std::strcmp(argv[1],"--silent-device")) {
            audioout::SilentDevice();
            return 0;
        }
        if (argc!=1) throw std::runtime_error("usage: audioout [--silent-device]");
        audioout::Stereo();
        audioout::GameEvents();
        audioout::Surround();
        audioout::Errors();
        audioout::Movies();
        audioout::Transitions();
        audioout::Lifetime();
        std::puts("audioout passed");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"audioout failed at %s\n",e.what());
        return 1;
    }
}
