#include "MovieXAudio.h"
#include "moviexaudio_fixture.h"

namespace moviexaudio {
using namespace Moho;
struct Audio final : MovieXAudioHost {
    U destroyed=0;
    struct Output final : Voice {
        U* destroyed=nullptr;
        void SetMatrix(U n,U m,const float* values) override { Matrix(n,m,values); }
        void Start() override { Event('P'); }
        void Stop() override { Event('T'); }
        void Flush() override { Event('F'); }
        void Destroy() override { Check(++*destroyed==1); Event('D'); }
        U Queued() override { return Queue(); }
        void Submit(const float* p,U n) override { moviexaudio::Submit(p,n); }
        void SetRatio(float ratio) override { Rate(ratio); }
    } voice;
    void Enter() override { Event('+'); }
    void Leave() override { Event('-'); }
    bool CreateEngine() override { return Engine(); }
    bool Initialize(U flags,U processors) override { return moviexaudio::Initialize(flags,processors); }
    void ReleaseEngine() override { Event('e'); }
    bool CreateMaster(U n,U hz) override { return Master(n,hz); }
    U MasterChannels() override { return Channels(); }
    void DestroyMaster() override { Event('d'); }
    Voice* CreateVoice(const Format& f,float ratio) override {
        Check(f.tag==0xfffe && f.extraBytes==22 && f.sampleFormat==3 && f.channels==6 && f.rate==48000);
        Check(f.bytesPerSecond==1152000 && f.blockAlign==24 && f.bits==32 && f.validBits==32 && f.channelMask==0x3f);
        voice.destroyed=&destroyed;
        return Source(ratio)?&voice:nullptr;
    }
};
struct Pump final : MovieAudioPump {
    std::function<void()> tick;
    bool Start(int priority,unsigned delay,std::function<void()> f) override {
        Check(priority==2 && delay==10);
        tick=std::move(f);
        return mode!=4;
    }
    void Stop() override { tick={}; }
    ~Pump() override { Check(!tick); }
};
struct Native {
    Audio audio;
    MovieXAudioSystem system{audio};
    bool active=false;
    Pump* pump=nullptr;
    std::unique_ptr<MovieXAudio> out;
    Native() {
        Check(!MovieXAudio::Create(system,std::make_unique<Pump>()));
        active=system.Acquire();
        if (!active) return;
        Check(system.Acquire());
        system.Release();
        pump=new Pump;
        out=MovieXAudio::Create(system,std::unique_ptr<MovieAudioPump>(pump));
    }
    ~Native() {
        out.reset();
        Check(audio.destroyed==U(mode>=4));
        if (active) system.Release();
    }
    bool Active() const { return active; }
    bool Ready() const { return bool(out); }
    void Bind(bool enabled) { out->SetCallback(enabled ? Samples:nullptr,&pass); }
    void Start() { out->Start(); }
    void Stop() { out->Stop(); }
    void Reset() { out->Reset(); }
    void SetRate(U n) { out->SetRate(n); }
    void Tick() { pump->tick(); }
};
// A faulty source must never let the interleaver read past the six 512-frame planes.
static void CheckOversize() {
    mode=7;
    channels=6;
    oversize=true;
    {
        Native out;
        out.Start();
        out.Bind(true);
        queued=3;
        out.Tick();
        Check(guarded==2 && pass==1);
    }
    oversize=false;
}
} // namespace moviexaudio
int main(int argc,char** argv) {
    moviexaudio::CheckOversize();
    return moviexaudio::Run<moviexaudio::Native>(argc,argv);
}
