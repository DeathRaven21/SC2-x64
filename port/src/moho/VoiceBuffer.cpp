#include "VoiceBuffer.h"
#include "CommandLine.h"
#include <cstring>

namespace Moho {
VoiceBuffer::VoiceBuffer(audio::VoiceOutput* host,const CommandLine* args):output(host) {
    const bool available=output && output->Available();
    if ((args && args->Find("/nosteamaudio")) || !available) return;
    constexpr audio::VoiceOutput::Format format{0x8000000,1,11025,2,2048};
    if (!output->Create(0x4ca,format,*this,stream) || !stream) return;
    if (!output->Play(*stream,-1,false,channel) || !channel) return;
    auto* group=output->FindGroup("VO");
    if (!group) return;
    output->SetGroup(*channel,*group);
    audio::VoiceOutput::Mix mix{};
    output->GetMix(*channel,mix);
    mix[2]=std::uint32_t(-10000);
    mix[17]|=0xf0;
    if (!output->SetMix(*channel,mix))
        output->Log("CRI FMOD: unable to set wet/dry mix on Steam Voice ");
}

VoiceBuffer::~VoiceBuffer() {
    if (channel) output->Stop(*channel);
    if (stream) output->Release(*stream);
}

void VoiceBuffer::Write(const void* source,unsigned bytes) {
    std::lock_guard<std::mutex> guard(mutex);
    auto* src=static_cast<const unsigned char*>(source);
    // The writer may lap the reader. It never moves the read cursor.
    for (unsigned i=0;i<bytes/2;++i) {
        std::memcpy(&samples[writePos],src+2*i,2);
        if (++writePos==capacity) {
            ++writeWraps;
            writePos=0;
        }
    }
}

void VoiceBuffer::Read(void* destination,unsigned bytes) {
    std::lock_guard<std::mutex> guard(mutex);
    auto* dst=static_cast<unsigned char*>(destination);
    for (unsigned i=0;i<bytes/2;++i) {
        if (readPos>=writePos && std::int32_t(readWraps)>=std::int32_t(writeWraps)) {
            std::memset(dst+2*i,0,2);
            continue;
        }
        std::memcpy(dst+2*i,&samples[readPos],2);
        if (++readPos==capacity) {
            ++readWraps;
            readPos=0;
        }
    }
}
} // namespace Moho
