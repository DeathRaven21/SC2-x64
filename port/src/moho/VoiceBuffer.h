#pragma once
#include <array>
#include <cstdint>
#include <mutex>

namespace Moho {
class CommandLine;
class VoiceBuffer;

namespace audio {
// A mixer that supports streamed voice supplies these operations. The host
// owns its handles and completes callbacks before releasing their stream.
struct VoiceOutput {
    struct Stream {};
    struct Channel {};
    struct Group {};
    struct Format {
        unsigned length,channels,frequency,sampleFormat,decodeSamples;
    };
    using Mix=std::array<std::uint32_t,19>;

    virtual ~VoiceOutput()=default;
    virtual bool Available()=0;
    virtual bool Create(unsigned mode,const Format&,VoiceBuffer&,Stream*&)=0;
    virtual bool Play(Stream&,int channel,bool paused,Channel*&)=0;
    virtual Group* FindGroup(const char*)=0;
    virtual void SetGroup(Channel&,Group&)=0;
    virtual void GetMix(Channel&,Mix&)=0;
    virtual bool SetMix(Channel&,const Mix&)=0;
    virtual void Stop(Channel&)=0;
    virtual void Release(Stream&)=0;
    virtual void Log(const char*)=0;
};
} // namespace audio

class VoiceBuffer {
public:
    explicit VoiceBuffer(audio::VoiceOutput*,const CommandLine* args=nullptr); // 0xb35470
    ~VoiceBuffer();                                                            // 0xb356c0
    void Write(const void* source,unsigned bytes);                              // 0xb357a0
    void Read(void* destination,unsigned bytes);                                // 0xb35710
    int StreamCallback(void* destination,unsigned bytes) {                      // 0xb35440
        Read(destination,bytes);
        return 0;
    }
private:
    static constexpr unsigned capacity=0x20000;
    std::array<std::uint16_t,capacity> samples{};
    unsigned writePos=0,readPos=0;
    std::uint32_t writeWraps=0,readWraps=0;
    audio::VoiceOutput* output;
    audio::VoiceOutput::Stream* stream=nullptr;
    audio::VoiceOutput::Channel* channel=nullptr;
    std::mutex mutex;
};
} // namespace Moho
