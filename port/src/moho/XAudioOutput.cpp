#include "XAudioOutput.h"
#include "XAudioBackend.h"
#include <array>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <utility>
#include <vector>

namespace Moho::audio {
struct XAudioOutput::Impl final : MovieXAudioHost {
    using Code=XAudioBackend::Code;
    static constexpr float MaxRatio=2.f;
    std::unique_ptr<XAudioBackend> backend;
    std::mutex errorLock;
    std::string error;
    unsigned masterChannels=0;
    MovieXAudioSystem movies{*this};

    explicit Impl(std::unique_ptr<XAudioBackend> driver):backend(std::move(driver)) {}

    bool Fail(const char* message) {
        std::lock_guard lock(errorLock);
        error=message;
        return false;
    }
    bool Check(Code code,const char* operation) {
        if (code>=0) return true;
        char message[128];
        std::snprintf(message,sizeof message,"XAudio %s failed (0x%08x)",operation,unsigned(code));
        return Fail(message);
    }

    // The movie pump can reuse a ring entry even without submitting a block.
    // Keep independent storage for each successful driver submission. Only
    // the completion callback can return that entry to the producer.
    struct Stream final : MovieXAudioHost::Voice {
        Impl& owner;
        unsigned stride;
        std::array<XAudioBackend::Completion,QueueBlocks> slots;
        std::vector<float> samples;
        // This member must die before the completion records and sample data.
        std::unique_ptr<XAudioBackend::Voice> voice;

        Stream(Impl& host,unsigned channels,std::unique_ptr<XAudioBackend::Voice> driver)
            :owner(host),stride(channels*sizeof(float)),samples(QueueBlocks*BlockFrames*channels),
             voice(std::move(driver)) {}

        bool Healthy() const {
            return owner.Check(owner.backend->Fault(),"engine") && owner.Check(voice->Fault(),"voice");
        }
        unsigned Count() const {
            unsigned count=0;
            for (auto& slot:slots) count+=slot.pending.load(std::memory_order_acquire);
            return count;
        }
        bool Copy(const float* data,unsigned bytes) {
            if (!Healthy()) return false;
            if (!data || !bytes || bytes%stride || bytes>BlockFrames*stride)
                return owner.Fail("Invalid XAudio sample block");
            for (unsigned i=0;i<slots.size();++i) {
                auto& slot=slots[i];
                bool free=false;
                if (!slot.pending.compare_exchange_strong(free,true,std::memory_order_acq_rel)) continue;
                auto* sample=samples.data()+i*BlockFrames*(stride/sizeof(float));
                std::memcpy(sample,data,bytes);
                Code status=voice->Submit(sample,bytes,slot);
                if (status<0) slot.Finish();
                return owner.Check(status,"submit");
            }
            return owner.Fail("XAudio queue is full");
        }
        bool Run(bool run) {
            return run ? owner.Check(voice->Start(),"start") : owner.Check(voice->Stop(),"stop");
        }
        bool Discard() { return owner.Check(voice->Flush(),"flush"); }
        bool Rate(float value) { return owner.Check(voice->SetRatio(value),"frequency ratio"); }

        void SetMatrix(unsigned from,unsigned to,const float* matrix) override {
            owner.Check(voice->SetMatrix(from,to,matrix),"output matrix");
        }
        void Start() override { Run(true); }
        void Stop() override { Run(false); }
        void Flush() override { Discard(); }
        void Destroy() override { delete this; }
        unsigned Queued() override { return Healthy()?Count():QueueBlocks; }
        void Submit(const float* data,unsigned bytes) override { Copy(data,bytes); }
        void SetRatio(float value) override { Rate(value); }
    };

    std::unique_ptr<Stream> stereo;
    bool opened=false,paused=false;
    float ratio=1;

    // MovieXAudioSystem owns the shared engine and master reference count.
    // Platform initialization is deferred until its first successful acquire.
    void Enter() override {}
    void Leave() override {}
    bool CreateEngine() override { return backend || Fail("Missing XAudio backend"); }
    bool Initialize(unsigned flags,unsigned processors) override {
        return Check(backend->Initialize(flags,processors),"initialize");
    }
    void ReleaseEngine() override {
        backend->Release();
        masterChannels=0;
    }
    bool CreateMaster(unsigned channels,unsigned rate) override {
        if (!Check(backend->CreateMaster(channels,rate,masterChannels),"mastering voice")) return false;
        return masterChannels || Fail("Missing XAudio output channels");
    }
    unsigned MasterChannels() override { return masterChannels; }
    void DestroyMaster() override {
        backend->DestroyMaster();
        masterChannels=0;
    }
    std::unique_ptr<Stream> Make(const Format& format,float limit) {
        if (!Check(backend->Fault(),"engine")) return {};
        std::unique_ptr<XAudioBackend::Voice> voice;
        if (!Check(backend->CreateVoice(format,limit,voice),"source voice")) return {};
        if (!voice) {
            Fail("Missing XAudio source voice");
            return {};
        }
        return std::make_unique<Stream>(*this,format.channels,std::move(voice));
    }
    Voice* CreateVoice(const Format& format,float limit) override {
        return Make(format,limit).release();
    }
    bool Healthy() {
        if (!opened) return Fail("Stereo output is closed");
        return stereo?stereo->Healthy():Check(backend->Fault(),"engine");
    }
    bool Ready() {
        if (!Healthy()) return false;
        if (stereo) return true;
        Format format;
        format.channels=Channels;
        format.channelMask=3;
        format.blockAlign=Channels*sizeof(float);
        format.rate=SampleRate;
        format.bytesPerSecond=format.blockAlign*SampleRate;
        auto next=Make(format,MaxRatio);
        if (!next || (ratio!=1 && !next->Rate(ratio)) || !next->Run(true)) return false;
        stereo=std::move(next);
        return true;
    }
};

XAudioOutput::XAudioOutput():XAudioOutput(XAudioBackend::Windows()) {}
XAudioOutput::XAudioOutput(std::unique_ptr<XAudioBackend> device):m(std::make_unique<Impl>(std::move(device))) {}
XAudioOutput::~XAudioOutput() { Close(); }

bool XAudioOutput::Open() {
    if (m->opened) return m->Healthy();
    {
        std::lock_guard lock(m->errorLock);
        m->error.clear();
    }
    if (!m->movies.Acquire()) return false;
    m->opened=true;
    if (m->Ready()) return true;
    Close();
    return false;
}
void XAudioOutput::Close() {
    if (!m->opened) return;
    Stop();
    m->opened=false;
    m->ratio=1;
    m->movies.Release();
}
unsigned XAudioOutput::Queued() const { return m->stereo?m->stereo->Count():0; }
unsigned XAudioOutput::Writable() const {
    return m->opened && !m->paused && m->Healthy()?QueueBlocks-Queued():0;
}

bool XAudioOutput::Submit(const float* data,unsigned frames) {
    if (!data || !frames || frames>BlockFrames) return m->Fail("Invalid stereo sample block");
    if (m->paused) return m->Fail("Stereo output is paused");
    return m->Ready() && m->stereo->Copy(data,frames*Channels*sizeof(float));
}
bool XAudioOutput::Pump(const Render& render) {
    if (!m->Healthy()) return false;
    if (m->paused) return true;
    if (!render) return m->Fail("Missing stereo render callback");
    if (!m->Ready()) return false;
    std::array<float,BlockFrames*Channels> buffer;
    for (unsigned left=Writable();left;--left) {
        buffer.fill(0.f);
        auto frames=render(buffer.data(),BlockFrames);
        if (!frames) break;
        if (!Submit(buffer.data(),frames)) return false;
    }
    return m->Healthy();
}
bool XAudioOutput::Pause(bool value) {
    if (!m->Healthy()) return false;
    if (value!=m->paused && m->stereo && !m->stereo->Run(!value)) return false;
    m->paused=value;
    return true;
}
bool XAudioOutput::Stop() {
    const bool stopped=m->paused;
    m->paused=false;
    if (!m->stereo) return true;
    bool ok=stopped || m->stereo->Run(false);
    if (!m->stereo->Discard()) ok=false;
    // A flush can leave a current buffer outstanding. Destroying the stopped
    // voice fences all callbacks before releasing its buffers.
    m->stereo.reset();
    return ok;
}
bool XAudioOutput::SetRate(unsigned rate) {
    if (!m->Healthy()) return false;
    if (std::uint64_t(rate)*1024<SampleRate || rate>SampleRate*Impl::MaxRatio)
        return m->Fail("Invalid stereo sample rate");
    const float ratio=float(rate)/SampleRate;
    if (m->stereo && !m->stereo->Rate(ratio)) return false;
    m->ratio=ratio;
    return true;
}
std::string XAudioOutput::Error() const {
    if (m->stereo) m->stereo->Healthy();
    else if (m->masterChannels) m->Check(m->backend->Fault(),"engine");
    std::lock_guard lock(m->errorLock);
    return m->error;
}
MovieXAudioSystem& XAudioOutput::Movies() { return m->movies; }
} // namespace Moho::audio
