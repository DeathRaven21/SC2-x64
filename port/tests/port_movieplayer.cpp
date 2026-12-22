#include "MovieSystem.h"
#include "D3DDevice.h"
#include "gpg/Texture.h"
#include "moviecodec_native.h"
#include "movieplayer_fixture.h"

namespace movieplayer {
using namespace Moho;
struct Threads : MovieThreadHost {
    void* BeginSuspended(MovieWorker&,U bytes) override { Check(bytes==0x2800); Begin(); return this; }
    void Priority(void*,int value) override { Check(value==-1); }
    void Resume(void*) override {}
    bool Active(void*) const override { return movieplayer::Active(); }
    void SleepFor(unsigned) override { Check(false); }
    void Close(void*) override { CloseThread(); }
};
struct Codec : movie64::Decoder {
    bool header=true;
    ~Codec() override { Closed(); }
    void SetFile(const char* path) override { Check(!std::strcmp(path,"resolved.usm")); Loaded(true); }
    void SetMemory(const char* data,unsigned size) override { Check(data==testMemory && size==100); Loaded(false); }
    void Pump() override { if (!header) movieplayer::Pump(); }
    int Info(MovieInfo& info) override {
        if (header) header=false;
        else { Trace('I'); info={Tracks(),Width(),Height(),Rate(),Total()}; }
        return 1;
    }
    unsigned Status() const override { return movieplayer::Status(); }
    void Prepare() override { movieplayer::Prepare(); }
    void AudioTrack(int n) override { Trace('A',n); }
    void SubtitleTrack(int n) override { Trace('T',n); }
    void Subtitle(char* p,unsigned size) override { movieplayer::Subtitle(p,size); }
    void SetPlayMode(unsigned n) override { Trace('M',n); }
    void Start() override { movieplayer::Start(); }
    void Pause(bool flag) override { Trace('z',flag); }
    void Stop() override { movieplayer::Stop(); }
    void Update() override { movieplayer::Update(); }
    int FrameReady() override { return movieplayer::FrameReady(); }
    void SkipFrame() override { Take(false); }
    void CopyFrame(const std::array<MoviePlane,3>&) override { Take(true); }
};
struct Provider : movie64::Host {
    std::unique_ptr<MovieCodec> Create(MovieFile&,MovieSystemTimer&,MovieSound&) override {
        return std::make_unique<Codec>();
    }
};
struct Surface : gpg::gal::Texture {
    Surface():gpg::gal::Texture({}) {}
    gpg::gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { return {}; }
    bool Unlock(U) override { return true; }
    void Bind(U) override {}
};
struct Sheet : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {1,1,1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return std::make_shared<Surface>(); }
};
struct Device : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> CreateTextureWithUsage(U w,U h,U,U usage,bool) override {
        if (w==Width() && h==Height() && usage==2) Trace('L');
        return mode==2?nullptr:std::make_shared<Sheet>();
    }
};
struct Native {
    Provider host;
    Threads threads;
    Device device;
    MovieSystem system;
    std::unique_ptr<IMauiMoviePlayer> movie;
    Native() {
        system.runtime.Initialize(host);
        system.runtime.files=&host.queue;
        system.resources=&device;
        system.threads=&threads;
        system.resolve=Resolve;
        system.copy=[](const char* name){
            Check(!std::strcmp(name,"resolved.usm"));
            return gpg::MemBuffer<char>{{},testMemory,testMemory+100};
        };
        system.idle=[] { Trace('y'); };
        system.beforeFrames=[] { Trace('V'); };
        auto ui=system.Maui();
        movie=ui.create();
    }
    bool Open(const char* name,bool stream,int subtitle,int audio) {
        return movie->Open(name,stream,subtitle,audio);
    }
    CMovie& Player() { return static_cast<CMovie&>(*movie); }
    void Close() { Player().Close(); }
    void SetTrack(int n) { Player().SetSubtitleTrack(n); }
    void Play(int n) { movie->Play(n); }
    void Stop() { movie->Stop(); }
    void Pause(bool value) { movie->Pause(value); }
    void Restart() { movie->Restart(); }
    void Update(bool value) { movie->Update(value); }
    void Caption() { Text(movie->Subtitle().c_str()); }
    void Query() {
        Trace('l',movie->IsLoaded());
        Trace('e',movie->IsFinished());
        Metadata(movie->Width(),movie->Height(),movie->GetNumFrames(),movie->GetFrameRate());
    }
};
// A device loss or a terminal codec status can preclude the first image.
// Do not invoke the original's blocking Play in these cases.
static void CheckInterruptedPlay() {
    struct NoFrame final : movie64::Decoder {
        unsigned status=Ready;
        int Info(MovieInfo& info) override { info={1,24,16,24000,1}; return 1; }
        unsigned Status() const override { return status; }
        void Start() override { status=Error; }
        void Stop() override { status=Stopped; }
    };
    struct Silent final : movie64::Host {
        std::unique_ptr<MovieCodec> Create(MovieFile&,MovieSystemTimer&,MovieSound&) override {
            return std::make_unique<NoFrame>();
        }
    } provider;
    struct NoThread final : MovieThreadHost {
        void* BeginSuspended(MovieWorker&,U) override { return this; }
        void Priority(void*,int) override {}
        void Resume(void*) override {}
        void Close(void*) override {}
        bool Active(void*) const override { return false; }
        void SleepFor(U) override { Check(false); }
    } threads;
    Device device;
    MovieSystem system;
    system.runtime.Initialize(provider);
    system.runtime.files=&provider.queue;
    system.threads=&threads;
    system.resources=&device;
    system.idle=[] { Check(false); };
    system.resolve=[](const char* p){ return std::string(p); };
    CMovie player(system);
    Check(player.Open("missing",true,-1,-1));
    player.Play(0);
    Check(player.IsFinished());
    player.OnDeviceEvent({SD3DDeviceEvent::Lost,false});
    player.Play(0);
    player.Stop();
    player.Close();
    Check(!player.IsLoaded());
}
} // namespace movieplayer
int main(int argc,char** argv) {
    movieplayer::CheckInterruptedPlay();
    return movieplayer::Run<movieplayer::Native>(argc,argv);
}
