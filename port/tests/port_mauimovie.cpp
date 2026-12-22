#include "mauitextures_native.h"
#include "mauimovie_fixture.h"
#include "shape_batch.h"
#include "../src/moho/MauiMovie.h"
#include "../src/moho/CommandLine.h"
#include "gpg/Log.h"

namespace mauitest {
using namespace Moho;
struct Player final : IMauiMoviePlayer {
    Sample& data;
    explicit Player(Sample& value):data(value) { Sample::Created(); }
    ~Player() override { Sample::Released(); }
    bool Open(const char* name,bool arg1,int a,int b) override { return data.Open(name,arg1,a,b); }
    void Play(int pos) override { data.Play(pos); }
    void Pause(bool value) override { data.Pause(value); }
    void Restart() override { Sample::Restart(); }
    void Stop() override { Sample::Stop(); }
    bool IsLoaded() const override { return data.Loaded(); }
    bool IsFinished() const override { return data.Finished(); }
    void Update(bool value) override { data.Update(value); }
    int Width() const override { return data.Width(); }
    int Height() const override { return data.Height(); }
    int GetNumFrames() const override { return data.Frames(); }
    float GetFrameRate() const override { return data.Rate(); }
    const std::string& Subtitle() const override { return data.Title(); }
    std::shared_ptr<ID3DTextureSheet> Plane(unsigned i) override { Sample::Plane(i);return {}; }
};
struct Log : gpg::LogTarget {
    Log() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1) std::printf(" {%s}",text.c_str());
    }
};
struct Native : maui64::TextureState {
    Sample data;
    const char* args[2]{"game","/NoMovie"};
    CommandLine disabled{2,args};
    MauiMovieHost host{nullptr,[this]{return std::make_unique<Player>(data);}};
    explicit Native(U n):data(n) {
        MAUI_RegisterMovieMethods(vm.Get(),&host);
    }
    CMauiMovie& Movie() { return dynamic_cast<CMauiMovie&>(*root->mChildren.front()); }
    void Disabled(bool value) { host.commandLine=value?&disabled:nullptr; }
    void Inspect() {
        auto& c=Movie();
        Check(c.GetDerivedObjectRef().mObj==&c && c.GetClass()->mSize==sizeof(c));
        Trace(bool(c.mMovie),c.mPlaying,c.mLoop,c.mStopped,c.mPaused,c.mNeedsFrameUpdate);
    }
    void Frame() { Movie().OnFrame(.125f);Inspect(); }
    void Pause(bool value) { Movie().Pause(value);Inspect(); }
    void Direct(bool valid) {
        auto& c=Movie();
        c.Loop(valid);
        c.Play();
        Check(c.IsLoaded()==(valid && (data.n&1)));
        if (valid) {
            Check(c.GetNumFrames()==data.Frames());
            Check(c.GetFrameRate()==data.Rate());
        }
        Inspect();
    }
    void Draw() {
        shapes::Session batch;
        Movie().mColor=0x77334400u+data.n;
        Movie().Draw(batch,1);
        batch.Flush();
    }
    void Dump() { Log log;Movie().Dump(); }
    void Temporary() {
        auto p=host.create();
        auto* raw=p.release();
        Check(!p && raw);
        p.reset(raw);
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
