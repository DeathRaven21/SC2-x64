#pragma once
#include "MovieXAudio.h"
#include <atomic>
#include <cstdint>
#include <memory>

namespace Moho::audio {
// The native platform and the headless fixture use the same queue. A negative
// status denotes failure. No game, movie or mixer callbacks run on the driver
// thread. Destroying a voice must finish every access to submitted data.
struct XAudioBackend {
    using Code=std::int32_t;
    using Format=MovieXAudioHost::Format;
    struct Completion {
        std::atomic<bool> pending{false};
        void Finish() noexcept { pending.store(false,std::memory_order_release); }
    };
    struct Voice {
        virtual ~Voice()=default;
        virtual Code SetMatrix(unsigned sources,unsigned destinations,const float*)=0;
        virtual Code Start()=0;
        virtual Code Stop()=0;
        virtual Code Flush()=0;
        // Successful submission borrows data until Finish or voice destruction.
        // A rejected submission retains no reference.
        virtual Code Submit(const float* samples,unsigned bytes,Completion&)=0;
        virtual Code SetRatio(float)=0;
        virtual Code Fault() const noexcept=0;
    };
    virtual ~XAudioBackend()=default;
    virtual Code Initialize(unsigned flags,unsigned processors)=0;
    virtual Code CreateMaster(unsigned channels,unsigned rate,unsigned& actual)=0;
    virtual Code CreateVoice(const Format&,float maxRatio,std::unique_ptr<Voice>&)=0;
    virtual Code Fault() const noexcept=0;
    virtual void DestroyMaster()=0;
    // Also called on partial initialization failure.
    virtual void Release()=0;
    static std::unique_ptr<XAudioBackend> Windows();
};
} // namespace Moho::audio
