#include "../moho/XAudioBackend.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <mmreg.h>
#include <xaudio2.h>
#include <atomic>
#include <memory>
#include <utility>

namespace Moho::audio {
namespace {
using Code=XAudioBackend::Code;
static_assert(sizeof(HRESULT)==sizeof(Code));
static_assert(sizeof(WAVEFORMATEXTENSIBLE)==40 && sizeof(WAVEFORMATEX)==18);
static_assert(std::atomic<Code>::is_always_lock_free && std::atomic<bool>::is_always_lock_free);

class Module {
    HMODULE handle=nullptr;
public:
    Module()=default;
    Module(const Module&)=delete;
    Module& operator=(const Module&)=delete;
    ~Module() { Reset(); }
    void Reset() {
        if (handle) FreeLibrary(handle);
        handle=nullptr;
    }
    bool Load(const wchar_t* name) {
        Reset();
        handle=LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        return handle!=nullptr;
    }
    template<class Function> Function Find(const char* name) const {
        return reinterpret_cast<Function>(GetProcAddress(handle,name));
    }
};

// The platform callback only retires buffers and records asynchronous errors.
// DestroyVoice waits for callbacks before the parent frees the sample storage.
class Source final : public XAudioBackend::Voice,private IXAudio2VoiceCallback {
    IXAudio2MasteringVoice& master;
    IXAudio2SourceVoice* stream=nullptr;
    std::atomic<Code> error{0};
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnStreamEnd() override {}
    void STDMETHODCALLTYPE OnBufferStart(void*) override {}
    void STDMETHODCALLTYPE OnLoopEnd(void*) override {}
    void STDMETHODCALLTYPE OnBufferEnd(void* context) override {
        static_cast<XAudioBackend::Completion*>(context)->Finish();
    }
    void STDMETHODCALLTYPE OnVoiceError(void*,HRESULT hr) override { error.store(hr); }

public:
    explicit Source(IXAudio2MasteringVoice& m):master(m) {}
    ~Source() override { if (stream) stream->DestroyVoice(); }

    HRESULT Create(IXAudio2& engine,const XAudioBackend::Format& f,float limit) {
        WAVEFORMATEXTENSIBLE wave{};
        wave.Format.wFormatTag=WORD(f.tag);
        wave.Format.nChannels=WORD(f.channels);
        wave.Format.nSamplesPerSec=f.rate;
        wave.Format.nAvgBytesPerSec=f.bytesPerSecond;
        wave.Format.nBlockAlign=WORD(f.blockAlign);
        wave.Format.wBitsPerSample=WORD(f.bits);
        wave.Format.cbSize=WORD(f.extraBytes);
        wave.Samples.wValidBitsPerSample=WORD(f.validBits);
        wave.dwChannelMask=f.channelMask;
        wave.SubFormat={f.sampleFormat,0,0x10,{0x80,0,0,0xaa,0,0x38,0x9b,0x71}};
        return engine.CreateSourceVoice(&stream,&wave.Format,0,limit,this);
    }
    Code SetMatrix(unsigned from,unsigned to,const float* values) override {
        return stream->SetOutputMatrix(&master,from,to,values);
    }
    Code Start() override { return stream->Start(); }
    Code Stop() override { return stream->Stop(); }
    Code Flush() override { return stream->FlushSourceBuffers(); }
    Code Submit(const float* samples,unsigned bytes,XAudioBackend::Completion& token) override {
        XAUDIO2_BUFFER buffer{};
        buffer.AudioBytes=bytes;
        buffer.pAudioData=reinterpret_cast<const BYTE*>(samples);
        buffer.pContext=&token;
        // No end-of-stream flag. The next block may arrive after an underrun.
        return stream->SubmitSourceBuffer(&buffer);
    }
    Code SetRatio(float value) override { return stream->SetFrequencyRatio(value); }
    Code Fault() const noexcept override { return error.load(); }
};

class WindowsOutput final : public XAudioBackend,private IXAudio2EngineCallback {
    Module com,audio;
    decltype(&::CoUninitialize) leave=nullptr;
    IXAudio2* engine=nullptr;
    IXAudio2MasteringVoice* master=nullptr;
    bool registered=false;
    std::atomic<Code> error{0};

    void STDMETHODCALLTYPE OnProcessingPassStart() override {}
    void STDMETHODCALLTYPE OnProcessingPassEnd() override {}
    void STDMETHODCALLTYPE OnCriticalError(HRESULT hr) override { error.store(hr); }

public:
    ~WindowsOutput() override { Release(); }
    Code Initialize(unsigned flags,unsigned processors) override {
        error.store(0);
        if (!com.Load(L"ole32.dll")) return HRESULT_FROM_WIN32(GetLastError());
        auto init=com.Find<decltype(&::CoInitializeEx)>("CoInitializeEx");
        auto uninit=com.Find<decltype(&::CoUninitialize)>("CoUninitialize");
        if (!init || !uninit) return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
        HRESULT hr=init(nullptr,COINIT_MULTITHREADED);
        if (SUCCEEDED(hr)) leave=uninit;
        else if (hr!=RPC_E_CHANGED_MODE) return hr; // the UI may already own its apartment

        decltype(&::XAudio2Create) create=nullptr;
        for (auto* name:{L"xaudio2_9.dll",L"xaudio2_8.dll"}) {
            if (!audio.Load(name)) continue;
            create=audio.Find<decltype(create)>("XAudio2Create");
            if (create) break;
        }
        if (!create) return HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND);
        hr=create(&engine,flags,XAUDIO2_PROCESSOR(processors));
        if (FAILED(hr)) return hr;
        hr=engine->RegisterForCallbacks(this);
        registered=SUCCEEDED(hr);
        return hr;
    }
    Code CreateMaster(unsigned channels,unsigned rate,unsigned& actual) override {
        HRESULT hr=engine->CreateMasteringVoice(&master,channels,rate);
        if (FAILED(hr)) return hr;
        XAUDIO2_VOICE_DETAILS details{};
        master->GetVoiceDetails(&details);
        actual=details.InputChannels;
        return hr;
    }
    Code CreateVoice(const Format& format,float limit,std::unique_ptr<Voice>& out) override {
        if (!master || !engine) return E_UNEXPECTED;
        auto next=std::make_unique<Source>(*master);
        HRESULT hr=next->Create(*engine,format,limit);
        if (SUCCEEDED(hr)) out=std::move(next);
        return hr;
    }
    Code Fault() const noexcept override { return error.load(); }
    void DestroyMaster() override {
        if (master) master->DestroyVoice();
        master=nullptr;
    }
    void Release() override {
        DestroyMaster();
        if (engine) {
            if (registered) engine->UnregisterForCallbacks(this);
            engine->Release();
        }
        engine=nullptr;
        registered=false;
        audio.Reset();
        if (leave) leave();
        leave=nullptr;
        com.Reset();
    }
};
} // namespace

std::unique_ptr<XAudioBackend> XAudioBackend::Windows() {
    return std::make_unique<WindowsOutput>();
}
} // namespace Moho::audio
