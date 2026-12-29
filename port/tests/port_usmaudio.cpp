// Standalone, entirely offline. No display, device or live profile.
#include "UsmAudio.h"
#include "UsmVideo.h"
#include "MovieXAudio.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace Moho;
using Byte=std::uint8_t;
void Check(bool ok,const char* label) {
    if (!ok) throw std::runtime_error(label);
}
struct Counter final : MovieCounter {
    std::uint64_t count=0;
    std::uint64_t Now() override { return count; }
    std::uint64_t Frequency() override { return 44100; }
};
struct Sink {
    MoviePCM cb=nullptr;
    void* context=nullptr;
    bool enabled=false;
    unsigned created=0,retired=0,rate=0;
    float pcm[6][512]{};
    struct Output final : MovieSoundOutput {
        Sink& sink;
        explicit Output(Sink& sink):sink(sink) { ++sink.created; }
        ~Output() override { ++sink.retired; }
        void SetCallback(MoviePCM cb,void* context) override { sink.cb=cb; sink.context=context; }
        void Start() override { sink.enabled=true; }
        void Stop() override { sink.enabled=false; }
        void Reset() override {}
        void SetRate(unsigned rate) override { sink.rate=rate; }
    };
    std::unique_ptr<MovieSoundOutput> Make() { return std::make_unique<Output>(*this); }
    unsigned Pull(unsigned count=512) {
        Check(count<=512,"oversize pull");
        if (!enabled || !cb) return 0;
        float* p[6];
        for (unsigned i=0;i<6;++i) {
            p[i]=pcm[i];
            std::fill_n(p[i],count,0.f);
        }
        unsigned actual=cb(context,6,p,count);
        Check(actual<=count,"long read");
        for (unsigned i=2;i<6;++i)
            for (unsigned j=0;j<count;++j) Check(!pcm[i][j],"nonzero surround");
        for (unsigned i=0;i<2;++i)
            for (unsigned j=actual;j<count;++j) Check(!pcm[i][j],"stale short read tail");
        return actual;
    }
    int Sample(unsigned ch,unsigned at) const {
        float v=pcm[ch][at]*32768.f;
        Check(v>=-32768 && v<=32767 && int(v)==v,"invalid PCM value");
        return int(v);
    }
};
void Store(Byte* p,unsigned value,unsigned width=2) {
    while (width) { p[--width]=Byte(value); value>>=8; }
}

std::vector<Byte> Signal(unsigned channels) {
    std::vector<Byte> data(64+3*18*channels+18);
    auto* p=data.data();
    p[0]=0x80;
    p[3]=60;
    p[4]=3;
    p[5]=18;
    p[6]=4;
    p[7]=Byte(channels);
    Store(p+8,44100,4);
    Store(p+12,65,4);
    Store(p+16,500);
    p[18]=4;
    Store(p+24,1200);
    Store(p+26,unsigned(-700));
    if (channels==2) {
        Store(p+28,unsigned(-500));
        Store(p+30,350);
    }
    std::memcpy(p+58,"(c)CRI",6);
    constexpr unsigned scales[]={0,400,32767};
    p+=64;
    for (unsigned block=0;block<3;++block)
        for (unsigned ch=0;ch<channels;++ch) {
            Store(p,scales[block]);
            for (unsigned j=0;j<16;++j) p[2+j]=Byte(17*j+block*53+ch*101+0x47);
            p+=18;
        }
    Store(p,0x8001);
    Store(p+2,14);
    return data;
}

void Vectors() {
    constexpr int expected[2][65]={
        {2713,3902,4817,5489,5973,6288,6478,6553,6533,6440,6287,6091,5860,5607,5337,5059,4776,4495,4218,3949,3689,3441,3204,2980,2768,2570,2385,2214,2055,1909,1775,1654,4345,4850,1993,-1522,-7130,-12349,-18803,-24171,-29812,-32768,-32768,-32007,-31848,-30569,-29610,-27314,-25174,-21579,-18060,-13037,-8066,-1588,4824,12717,20507,23317,27318,27417,29601,28620,30326,29355,-32768},
        {-1182,-1720,-2138,-2453,-2683,-2840,-2938,-2986,-2993,-2966,-2912,-2836,-2743,-2637,-2522,-2400,-2273,-2143,-2012,-1880,-1749,-1619,-1492,-1367,-1245,-1142,-1055,-981,-918,-864,-818,-778,-1540,-1733,-2270,-1874,-1537,-48,1546,4410,7459,11825,16397,22287,28367,32767,32767,29199,28424,24683,24220,21176,15295,8408,-12,-8365,-17375,-25609,-32768,-32768,-32768,-32768,-32768,-32408,1004}
    };
    for (unsigned channels:{1u,2u}) {
        Sink sink;
        MovieSound sound([&]{ return sink.Make(); });
        UsmAudio audio(sound);
        auto bytes=Signal(channels);
        audio.Header(3,44100,channels,65);
        audio.Data(3,bytes.data(),71);
        audio.Data(3,bytes.data()+71,bytes.size()-71);
        audio.Finish();
        audio.Start(1);
        Check(!sink.created,"ordinal confused with ID");
        audio.Start(3);
        Check(sink.enabled && sink.rate==44100,"rate");
        unsigned at=0;
        for (unsigned count:{5u,27u,16u,16u,512u}) {
            audio.Update({at,44100});
            auto n=sink.Pull(count);
            Check(n==std::min(count,65-at),"read length");
            for (unsigned j=0;j<n;++j)
                for (unsigned ch=0;ch<2;++ch)
                    Check(sink.Sample(ch,j)==expected[ch%channels][j+at],"synthetic sample");
            at+=n;
        }
        Check(at==65 && !sink.Pull(),"eof");
        audio.Start(3);
        Check(sink.Pull()==65 && sink.Sample(0,0)==expected[0][0],"rewind");
        audio.Stop();
        Check(!sink.enabled && !sink.cb && sink.created==2 && sink.retired==2,"callback release");
    }
    for (unsigned i=0;i<10;++i) {
        Sink sink;
        MovieSound sound([&]{ return sink.Make(); });
        UsmAudio audio(sound);
        auto bytes=Signal(2);
        switch (i) {
        case 0: bytes.resize(3); break;
        case 1: bytes[4]=2; break;
        case 2: bytes[5]=1; break;
        case 3: bytes[18]=2; break;
        case 4: bytes[7]=1; break;
        case 5: bytes[58]=0; break;
        case 6: bytes.resize(70); break;
        case 7: bytes.push_back(0); break;
        case 8: bytes.back()=0; bytes[bytes.size()-18]=0; break;
        case 9: Store(bytes.data()+12,0xffffffffu,4); break;
        }
        audio.Header(0,44100,2,(i==9?0xffffffffu:65u));
        audio.Data(0,bytes.data(),bytes.size());
        audio.Finish();
        audio.Start(0);
        Check(!sink.created,"invalid track accepted");
    }
    std::puts("Mono and stereo predictors, partial blocks, clipping, restart, end and 10 invalid tracks passed");
}

gpg::MemBuffer<char> Read(const char* directory,const char* clip) {
    std::ifstream file(std::string(directory)+"/"+clip+".win.usm",std::ios::binary|std::ios::ate);
    Check(bool(file),"movie file");
    std::streamoff size=file.tellg();
    Check(size>0 && size<32000000,"unexpected file size");
    auto bytes=gpg::AllocMemBuffer(unsigned(size));
    file.seekg(0);
    Check(bool(file.read(bytes.mBegin,size)),"movie read");
    return bytes;
}

void Stock(const gpg::MemBuffer<char>& bytes,int track,unsigned samples,std::uint64_t expected) {
    Sink sink;
    Counter clock;
    auto host=CreateUsmVideoHost();
    MovieRuntime runtime;
    runtime.clock=&clock;
    runtime.audio=[&]{ return sink.Make(); };
    runtime.Initialize(*host);
    MovieDecoder movie;
    Check(movie.Open(runtime,nullptr,&bytes),"open clip");
    MovieInfo info;
    Check(movie->Info(info) && info.tracks==1 && info.frames && info.rateMilli,"movie header");
    if (track>=0) movie->AudioTrack(track);
    movie->Prepare();
    Check(!sink.created,"premature playback");
    movie->Start();
    Check(sink.created==1 && sink.rate==44100,"missing ADX output");
    std::uint64_t hash=14695981039346656037ull;
    unsigned played=0;
    int first[2]{},seek[2]{};
    while (played<samples) {
        movie->Update();
        unsigned n=sink.Pull();
        Check(n==std::min(512u,samples-played),"unexpected sample count");
        for (unsigned i=0;i<n;++i)
            for (unsigned ch=0;ch<2;++ch) {
                int x=sink.Sample(ch,i);
                if (!played && !i) first[ch]=x;
                if (played+i==11025) seek[ch]=x;
                hash=(hash^std::uint16_t(x))*1099511628211ull;
            }
        played+=n;
        clock.count+=n;
        if (played==1024) {
            movie->Pause(true);
            clock.count+=44100;
            movie->Update();
            Check(!sink.enabled && !sink.Pull(),"paused samples");
            movie->Pause(false);
        }
    }
    Check(!sink.Pull(),"extra sample");
    Check(hash==expected,"PCM mismatch");
    movie->Stop();
    Check(sink.retired==1 && !sink.cb,"stop did not retire callback");
    movie->Start();
    movie->Update();
    Check(movie->Decode() && movie->FrameReady(),"first rewind frame");
    movie->SkipFrame();
    Check(movie->Decode() && !movie->FrameReady(),"stale rewind clock");
    Check(sink.Pull()==512 && sink.Sample(0,0)==first[0] && sink.Sample(1,0)==first[1],"restart");
    Check(sink.Pull()==512 && sink.Pull()==512 && sink.Pull()==512 && !sink.Pull(),"unbounded prefetch");
    clock.count+=11025;
    movie->Update();
    // More than 8192 stale frames. Catch up in bounded pieces without
    // either losing predictor history or returning the stale interval.
    Check(!sink.Pull(),"catch-up budget");
    Check(sink.Pull()==512 && sink.Sample(0,0)==seek[0] && sink.Sample(1,0)==seek[1],"clock recovery");
    movie->Stop();
    movie->AudioTrack(1);
    movie->Start();
    Check(sink.created==2 && !sink.Pull(),"unknown track opened a voice");
    movie->Update();
    Check(movie->Decode() && movie->FrameReady(),"missing-track video fallback");
    movie->SkipFrame();
    movie.Close();
    Check(!sink.cb && sink.created==sink.retired,"dangling callback");
    std::printf("track %d samples %u at 44100 PCM %016llx, pause, end, restart and clock recovery passed\n",
                track,samples,static_cast<unsigned long long>(hash));
}

struct Wake final : MovieAudioPump {
    std::function<void()>& wake;
    explicit Wake(std::function<void()>& fn):wake(fn) {}
    bool Start(int priority,unsigned interval,std::function<void()> tick) override {
        Check(priority==2 && interval==10,"movie pump timing");
        wake=std::move(tick);
        return true;
    }
    void Stop() override { wake={}; }
};
struct Device final : MovieXAudioHost {
    unsigned enters=0,leaves=0,created=0;
    struct Output final : Voice {
        unsigned queued=0,blocks=0,retired=0,nonzero=0;
        float ratio=0;
        bool playing=false;
        void SetMatrix(unsigned n,unsigned m,const float*) override { Check(n==6 && m==2,"voice matrix"); }
        void Start() override { playing=true; }
        void Stop() override { playing=false; }
        void Flush() override { queued=0; }
        void Destroy() override { ++retired; }
        unsigned Queued() override { return queued; }
        void Submit(const float* p,unsigned bytes) override {
            Check(bytes && bytes<=512*24 && bytes%24==0,"voice format");
            ++queued;
            ++blocks;
            for (unsigned i=0;i<bytes/24;++i) {
                if (p[6*i] || p[6*i+1]) ++nonzero;
                for (unsigned c=2;c<6;++c) Check(!p[6*i+c],"surround channel");
            }
        }
        void SetRatio(float v) override { ratio=v; }
    } voice;
    void Enter() override { ++enters; }
    void Leave() override { ++leaves; }
    bool CreateEngine() override { return true; }
    bool Initialize(unsigned,unsigned) override { return true; }
    void ReleaseEngine() override {}
    bool CreateMaster(unsigned,unsigned rate) override { return rate==48000; }
    unsigned MasterChannels() override { return 2; }
    void DestroyMaster() override {}
    Voice* CreateVoice(const Format& format,float ratio) override {
        Check(format.channels==6 && format.rate==48000 && ratio==2.f,"movie voice");
        ++created;
        return &voice;
    }
};

void Host(const gpg::MemBuffer<char>& bytes) {
    Device fake;
    std::function<void()> wake;
    MovieXAudioSystem system(fake);
    Check(system.Acquire(),"fake system");
    Counter clock;
    auto host=CreateUsmVideoHost();
    MovieRuntime runtime;
    runtime.clock=&clock;
    runtime.audio=[&]{ return MovieXAudio::Create(system,std::make_unique<Wake>(wake)); };
    runtime.Initialize(*host);
    MovieDecoder movie;
    Check(movie.Open(runtime,nullptr,&bytes),"voice movie");
    MovieInfo info;
    Check(movie->Info(info),"voice metadata");
    movie->Start();
    Check(wake && fake.voice.playing && fake.voice.queued==1 && !fake.voice.nonzero,"initial silence");
    Check(std::abs(fake.voice.ratio-44100.f/48000.f)<.000001f,"resampling ratio");
    wake();
    Check(fake.voice.queued==4 && fake.voice.nonzero,"silent voice");
    movie->Pause(true);
    fake.voice.queued=0;
    auto before=fake.voice.nonzero;
    wake();
    Check(fake.voice.nonzero==before,"pause emitted samples");
    movie->Pause(false);
    std::uint64_t consumed=0;
    for (unsigned i=0;i<info.frames;++i) {
        clock.count=(std::uint64_t(i)*44100000+info.rateMilli-1)/info.rateMilli;
        movie->Update();
        int decoded=movie->Decode();
        if (!decoded || !movie->FrameReady()) {
            std::fprintf(stderr,"frame %u / %u rate %u at %llu decoded %d ready %d state %d\n",i,
                         info.frames,info.rateMilli,static_cast<unsigned long long>(clock.count),
                         decoded,movie->FrameReady(),int(movie->Status()));
            throw std::runtime_error("video not due with active voice");
        }
        movie->SkipFrame();
        // A real 44.1 kHz voice does not drain four blocks every video
        // frame. Release only the blocks consumed at this sample time.
        for (;consumed+512<=clock.count;consumed+=512) {
            if (fake.voice.queued) --fake.voice.queued;
            wake();
        }
    }
    clock.count=(std::uint64_t(info.frames)*44100000+info.rateMilli-1)/info.rateMilli;
    movie->Update();
    Check(movie->Status()==MovieCodec::Ended && !wake && !fake.voice.playing,"end did not retire voice");
    movie->Start();
    Check(wake && fake.created==2,"voice restart");
    // The window stops updating for 64 audio blocks. The first submitted
    // block after restart was silent. The other 68 contain real samples.
    Check(fake.voice.queued==1,"restart silence");
    wake();
    for (unsigned i=0;i<65;++i) {
        --fake.voice.queued;
        wake();
        Check(fake.voice.queued==4,"starved voice during display reset");
    }
    clock.count+=64*512;
    movie->Update();
    const auto due=std::uint64_t(64*512)*info.rateMilli/44100000;
    Check(due>1 && due<info.frames,"stall test duration");
    Check(movie->Decode() && movie->FrameReady(),"missing initial frame");
    movie->SkipFrame();
    for (unsigned i=1;i<=due;++i) {
        Check(movie->Decode() && bool(movie->FrameReady())==(i==due),"movie lost audio clock");
    }
    movie.Close();
    Check(!wake && fake.voice.retired==2 && !fake.voice.queued,"open voice after close");
    runtime.Shutdown();
    system.Release();
    Check(fake.enters==1 && fake.leaves==1,"unbalanced host");
    std::printf("Manual 6-channel movie voice, %u video frames, %u blocks and %u lifetimes passed\n",
                info.frames,fake.voice.blocks,fake.voice.retired);
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Vectors();
        auto opening=Read(argv[1],"FMV_CYB_C06_OPENING");
        Stock(opening,-1,588000,0x12493333fdcfa298ull);
        Host(opening);
        auto outro=Read(argv[1],"FMV_CYB_OUTRO");
        Stock(outro,0,1879040,0x294d74dcfe4ad049ull);
        Stock(outro,3,1878016,0x470ea37157eb2c5bull);
        Host(outro);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"usmaudio %s\n",e.what());
        return 1;
    }
}
