#include "CommandLine.h"
#include "VoiceBuffer.h"
#include "voicebuffer_fixture.h"

namespace voicebuffer {
using namespace Moho;
struct Device final : audio::VoiceOutput {
    Stream stream;
    Channel channel;
    Group group;
    bool Available() override { return voicebuffer::Available(); }
    bool Create(unsigned mode,const Format& f,VoiceBuffer&,Stream*& out) override {
        if (!voicebuffer::Create(mode,f.length,f.channels,f.frequency,f.sampleFormat,f.decodeSamples))
            return false;
        out=&stream;
        return true;
    }
    bool Play(Stream& s,int index,bool paused,Channel*& out) override {
        Check(&s==&stream);
        if (!voicebuffer::Play(index,paused)) return false;
        out=&channel;
        return true;
    }
    Group* FindGroup(const char* name) override {
        return Category(name) && voicebuffer::Group()?&group:nullptr;
    }
    void SetGroup(Channel& c,Group& g) override { Check(&c==&channel && &g==&group);Event('S'); }
    void GetMix(Channel& c,Mix& mix) override { Check(&c==&channel);voicebuffer::Mix(mix.data()); }
    bool SetMix(Channel& c,const Mix& mix) override { Check(&c==&channel);return Set(mix.data()); }
    void Stop(Channel& c) override { Check(&c==&channel);Event('X'); }
    void Release(Stream& s) override { Check(&s==&stream);Event('D'); }
    void Log(const char* text) override { voicebuffer::Log(text); }
};
struct Native {
    Device device;
    const char* args[2]{"voice","/NoSteamAudio"};
    CommandLine options{mode==2?2:1,args};
    std::unique_ptr<VoiceBuffer> buffer=std::make_unique<VoiceBuffer>(mode?&device:nullptr,&options);
    void Write(const void* src,U bytes) { buffer->Write(src,bytes); }
    void Read(void* dst,U bytes,bool callback) {
        if (callback) Check(!buffer->StreamCallback(dst,bytes));
        else buffer->Read(dst,bytes);
    }
};
} // namespace voicebuffer

int main(int argc,char** argv) { return voicebuffer::Run<voicebuffer::Native>(argc,argv); }
