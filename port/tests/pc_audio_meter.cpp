// Windows 10 build 20348+ only. No device, microphone or whole-system capture.
// clang++ -std=c++17 -O2 -static -municode pc_audio_meter.cpp -lole32 -luuid -o pc_audio_meter.exe
// Start the game yourself. Pass its PID and full executable path to verify the target.
// --pid N --image PATH --seconds N --output NEW.csv [--ready NEW.txt]
// Ten-millisecond stereo bins at 48 kHz. Peak and RMS are linear, 1.0 is full scale.
// signal_frames counts frames with either channel nonzero. flags combines WASAPI buffer flags.
// The optional marker contains PID and QPC start in 100 ns units. Stream time counts frames.
// packet_ms and arrival_ms are relative to that QPC start. -1 means no valid packet timestamp.
// Exit 2 arguments, 3 unsupported OS, 4 target, 5 file, 6 activation, 7 audio setup,
// 8 capture failure, 9 no delivered frames, 10 short stream. Early target exit is reported.
// https://learn.microsoft.com/en-us/samples/microsoft/windows-classic-samples/applicationloopbackaudio-sample/
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <string>

#if __has_include(<audioclientactivationparams.h>)
#include <audioclientactivationparams.h>
#endif
#ifndef VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK
// Minimal wire layout from the Windows SDK for versions of MinGW missing
// audioclientactivationparams.h. Only the process-tree inclusion mode is used.
constexpr wchar_t VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK[]=L"VAD\\Process_Loopback";
constexpr DWORD AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK=1;
constexpr DWORD PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE=0;
struct AUDIOCLIENT_ACTIVATION_PARAMS {
    DWORD ActivationType;
    struct { DWORD TargetProcessId,ProcessLoopbackMode; } ProcessLoopbackParams;
};
#endif
static_assert(sizeof(AUDIOCLIENT_ACTIVATION_PARAMS)==12);

namespace {
using Microsoft::WRL::ComPtr;
constexpr unsigned rate=48000,framesPerBin=rate/100;
enum Exit { Usage=2,Unsupported,WrongTarget,FileError,Activation,Setup,Capture,NoFrames,ShortStream };
[[noreturn]] void Fail(Exit code,const char* what,HRESULT hr=S_OK) {
    std::fprintf(stderr,"%s",what);
    if (FAILED(hr)) std::fprintf(stderr," (0x%08lx)",static_cast<unsigned long>(hr));
    std::fputc('\n',stderr);
    throw code;
}
void Check(HRESULT hr,Exit code,const char* what) { if (FAILED(hr)) Fail(code,what,hr); }

struct Handle {
    HANDLE h;
    explicit Handle(HANDLE value):h(value) {}
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle() { if (h && h!=INVALID_HANDLE_VALUE) CloseHandle(h); }
};
struct Output : Handle {
    explicit Output(const wchar_t* path)
        : Handle(CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr)) {
        if (h==INVALID_HANDLE_VALUE) Fail(FileError,"Could not create new meter file",HRESULT_FROM_WIN32(GetLastError()));
    }
    void Write(const std::string& line) {
        DWORD written=0;
        if (!line.empty() && (!WriteFile(h,line.data(),DWORD(line.size()),&written,nullptr) || written!=line.size()))
            Fail(FileError,"Could not write meter file");
    }
};
struct Com {
    Com() { Check(CoInitializeEx(nullptr,COINIT_MULTITHREADED),Setup,"COM initialization failed"); }
    ~Com() { CoUninitialize(); }
};
struct Options {
    DWORD pid=0,seconds=0;
    const wchar_t *image=nullptr,*output=nullptr,*ready=nullptr;
};
[[noreturn]] void UsageError() {
    Fail(Usage,"pc_audio_meter --pid N --image FULL_EXE_PATH --seconds 1..3600 --output NEW.csv [--ready NEW.txt]");
}
DWORD Number(const wchar_t* s) {
    if (!*s) UsageError();
    DWORD n=0;
    for (;*s;++s) {
        if (*s<L'0' || *s>L'9' || n>(MAXDWORD-(*s-L'0'))/10) UsageError();
        n=n*10+(*s-L'0');
    }
    if (!n) UsageError();
    return n;
}
Options Parse(int argc,wchar_t** argv) {
    Options o;
    for (int i=1;i<argc;i+=2) {
        if (i+1>=argc || !*argv[i+1]) UsageError();
        auto key=argv[i],value=argv[i+1];
        if (!std::wcscmp(key,L"--pid") && !o.pid) o.pid=Number(value);
        else if (!std::wcscmp(key,L"--image") && !o.image) o.image=value;
        else if (!std::wcscmp(key,L"--seconds") && !o.seconds) o.seconds=Number(value);
        else if (!std::wcscmp(key,L"--output") && !o.output) o.output=value;
        else if (!std::wcscmp(key,L"--ready") && !o.ready) o.ready=value;
        else UsageError();
    }
    if (!o.pid || !o.seconds || o.seconds>3600 || !o.image || !o.output) UsageError();
    if (o.ready && !_wcsicmp(o.ready,o.output)) UsageError();
    return o;
}
void VerifyTarget(const Options& o,HANDLE target) {
    if (!target || o.pid==GetCurrentProcessId() || WaitForSingleObject(target,0)!=WAIT_TIMEOUT)
        Fail(WrongTarget,"Target PID is not a live game process");
    DWORD session=0,here=0;
    if (!ProcessIdToSessionId(o.pid,&session) || !ProcessIdToSessionId(GetCurrentProcessId(),&here) || session!=here)
        Fail(WrongTarget,"Target is outside the launching Windows session");
    if (std::wcslen(o.image)<4 || o.image[1]!=L':' || (o.image[2]!=L'\\' && o.image[2]!=L'/'))
        Fail(WrongTarget,"Expected an absolute local executable path");
    wchar_t drive[]={o.image[0],L':',L'\\',0};
    if (GetDriveTypeW(drive)==DRIVE_REMOTE) Fail(WrongTarget,"Expected a local game executable");
    wchar_t expected[32768],actual[32768];
    DWORD len=32768;
    DWORD n=GetFullPathNameW(o.image,32768,expected,nullptr);
    if (!n || n>=32768 || !QueryFullProcessImageNameW(target,0,actual,&len) || _wcsicmp(expected,actual))
        Fail(WrongTarget,"PID does not match the supplied executable path");
    auto* name=std::wcsrchr(actual,L'\\');
    if (!name) Fail(WrongTarget,"Invalid game executable name");
    ++name;
    if (!_wcsicmp(name,L"pc_audio_meter_fixture.exe")) {
        DWORD used=GetModuleFileNameW(nullptr,expected,32768);
        auto* slash=(used && used<32768) ? std::wcsrchr(expected,L'\\') : nullptr;
        if (!slash || slash-expected+1!=name-actual || _wcsnicmp(expected,actual,name-actual))
            Fail(WrongTarget,"Test fixture must be beside this meter");
        return;
    }
    auto size=std::wcslen(name);
    if (size<5 || _wcsicmp(name+size-4,L".exe") ||
        (_wcsicmp(name,L"SupremeCommander2.exe") && _wcsnicmp(name,L"port64_stockplay",16) &&
         _wcsnicmp(name,L"SC2-x64",7)))
        Fail(WrongTarget,"Only the SC2 game and test executables are supported");
}

class Completion final : public IActivateAudioInterfaceCompletionHandler, public IAgileObject {
    LONG references=1;
public:
    Handle done{CreateEventW(nullptr,TRUE,FALSE,nullptr)};
    HRESULT result=E_PENDING;
    ComPtr<IAudioClient> client;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** dest) override {
        if (!dest) return E_POINTER;
        *dest=nullptr;
        if (iid==__uuidof(IUnknown) || iid==__uuidof(IActivateAudioInterfaceCompletionHandler))
            *dest=static_cast<IActivateAudioInterfaceCompletionHandler*>(this);
        else if (iid==__uuidof(IAgileObject)) *dest=static_cast<IAgileObject*>(this);
        else return E_NOINTERFACE;
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&references); }
    ULONG STDMETHODCALLTYPE Release() override {
        auto n=InterlockedDecrement(&references);
        if (!n) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation* action) override {
        ComPtr<IUnknown> activated;
        HRESULT status=E_FAIL;
        result=action->GetActivateResult(&status,activated.GetAddressOf());
        if (SUCCEEDED(result)) result=status;
        if (SUCCEEDED(result)) result=activated ? activated.As(&client) : E_NOINTERFACE;
        SetEvent(done.h);
        return S_OK;
    }
};
ComPtr<IAudioClient> Activate(const Options& o,HANDLE target) {
    using VersionFn=LONG (WINAPI*)(OSVERSIONINFOW*);
    auto version=reinterpret_cast<VersionFn>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion"));
    OSVERSIONINFOW os{};
    os.dwOSVersionInfoSize=sizeof(os);
    if (!version || version(&os)!=0 || os.dwBuildNumber<20348)
        Fail(Unsupported,"Process loopback requires Windows build 20348 or newer");
    static auto module=LoadLibraryExW(L"Mmdevapi.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto start=module ? reinterpret_cast<decltype(&ActivateAudioInterfaceAsync)>(
        GetProcAddress(module,"ActivateAudioInterfaceAsync")) : nullptr;
    if (!start) Fail(Unsupported,"Windows process loopback API is unavailable");
    AUDIOCLIENT_ACTIVATION_PARAMS params{};
    params.ActivationType=AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK;
    params.ProcessLoopbackParams.TargetProcessId=o.pid;
    params.ProcessLoopbackParams.ProcessLoopbackMode=PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
    PROPVARIANT blob{};
    blob.vt=VT_BLOB;
    blob.blob.cbSize=sizeof(params);
    blob.blob.pBlobData=reinterpret_cast<BYTE*>(&params);
    ComPtr<Completion> handler;
    handler.Attach(new Completion);
    if (!handler->done.h) Fail(Activation,"Could not create activation event");
    ComPtr<IActivateAudioInterfaceAsyncOperation> action;
    Check(start(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK,__uuidof(IAudioClient),&blob,handler.Get(),
                action.GetAddressOf()),Activation,"Process loopback activation could not start");
    HANDLE events[]={target,handler->done.h};
    DWORD event=WaitForMultipleObjects(2,events,FALSE,10000);
    if (event==WAIT_OBJECT_0) Fail(WrongTarget,"Game exited during process loopback activation");
    if (event!=WAIT_OBJECT_0+1) Fail(Activation,"Process loopback activation timed out or failed");
    Check(handler->result,Activation,"Windows rejected process loopback activation");
    return handler->client;
}

struct Bin {
    unsigned frames=0,signal=0,flags=0;
    double peak[2]{},power[2]{},packetMs=0,arrivalMs=0;
    void Add(const float* p) {
        ++frames;
        if (!p) return;
        if (p[0] || p[1]) ++signal;
        for (int i=0;i<2;++i) {
            double v=std::fabs(double(p[i]));
            peak[i]=std::max(peak[i],v);
            power[i]+=v*v;
        }
    }
    std::string Row(UINT64 offset) const {
        char line[320];
        std::snprintf(line,sizeof line,"%llu,%.3f,%.3f,%.3f,%u,%u,%.9f,%.9f,%.9f,%.9f,%.9f,%.9f,%u\n",
            offset,1000.*offset/rate,packetMs,arrivalMs,frames,signal,
            std::max(peak[0],peak[1]),std::sqrt((power[0]+power[1])/(2.*frames)),
            peak[0],peak[1],std::sqrt(power[0]/frames),std::sqrt(power[1]/frames),flags);
        return line;
    }
};
UINT64 Clock100ns() {
    LARGE_INTEGER clock,hz;
    QueryPerformanceFrequency(&hz);
    QueryPerformanceCounter(&clock);
    return (clock.QuadPart/hz.QuadPart)*10000000+(clock.QuadPart%hz.QuadPart)*10000000/hz.QuadPart;
}
int Measure(const Options& o) {
    Handle target{OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,o.pid)};
    VerifyTarget(o,target.h);
    if (o.ready && GetFileAttributesW(o.ready)!=INVALID_FILE_ATTRIBUTES)
        Fail(FileError,"Choose an unused ready marker path");
    Com com;
    Handle audio{CreateEventW(nullptr,FALSE,FALSE,nullptr)};
    if (!audio.h) Fail(Setup,"Could not create audio event");
    auto client=Activate(o,target.h);
    WAVEFORMATEX format{};
    format.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;
    format.nChannels=2;
    format.nSamplesPerSec=rate;
    format.wBitsPerSample=32;
    format.nBlockAlign=8;
    format.nAvgBytesPerSec=rate*format.nBlockAlign;
    constexpr DWORD flags=AUDCLNT_STREAMFLAGS_LOOPBACK|AUDCLNT_STREAMFLAGS_EVENTCALLBACK|
                          AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM;
    Check(client->Initialize(AUDCLNT_SHAREMODE_SHARED,flags,1000000,0,&format,nullptr),
          Setup,"Process loopback format initialization failed");
    ComPtr<IAudioCaptureClient> capture;
    Check(client->GetService(IID_PPV_ARGS(&capture)),Setup,"Capture service unavailable");
    Check(client->SetEventHandle(audio.h),Setup,"Could not set audio event");
    VerifyTarget(o,target.h);
    Output output(o.output);
    output.Write("first_frame,stream_ms,packet_ms,arrival_ms,frames,signal_frames,peak,rms,left_peak,right_peak,left_rms,right_rms,flags\n");
    const UINT64 begin=Clock100ns(),duration=UINT64(o.seconds)*10000000;
    const UINT64 deadline=duration+2500000; // Allow the final 10 ms packet to arrive.
    Check(client->Start(),Setup,"Could not start process loopback");
    struct StopOnError {
        IAudioClient* stream;
        ~StopOnError() { if (stream) stream->Stop(); }
    } running{client.Get()};
    if (o.ready) Output(o.ready).Write(std::to_string(o.pid)+","+std::to_string(begin)+"\n");
    HANDLE events[]={target.h,audio.h};
    UINT64 samples=0,signals=0;
    Bin bin;
    bool exited=false;
    for (;;) {
        UINT64 elapsed=Clock100ns()-begin;
        DWORD ms=elapsed<deadline ? DWORD(std::min<UINT64>(100,(deadline-elapsed+9999)/10000)) : 0;
        auto state=WaitForMultipleObjects(2,events,FALSE,ms);
        if (state==WAIT_OBJECT_0) { exited=true;break; }
        if (state!=WAIT_OBJECT_0+1 && state!=WAIT_TIMEOUT) Fail(Capture,"Audio wait failed");
        while (samples<UINT64(o.seconds)*rate) {
            UINT32 n=0;
            Check(capture->GetNextPacketSize(&n),Capture,"Cannot inspect audio packet");
            if (!n) break;
            BYTE* bytes=nullptr;
            DWORD packetFlags=0;
            UINT64 qpc=0;
            auto status=capture->GetBuffer(&bytes,&n,&packetFlags,nullptr,&qpc);
            if (status==AUDCLNT_S_BUFFER_EMPTY) break;
            Check(status,Capture,"Cannot read audio packet");
            const auto* pcm=reinterpret_cast<const float*>(bytes);
            const bool silent=(packetFlags&AUDCLNT_BUFFERFLAGS_SILENT)!=0;
            const double arrival=(Clock100ns()-begin)/10000.;
            std::string rows;
            for (UINT32 i=0;i<n && samples<UINT64(o.seconds)*rate;++i) {
                if (!silent && (!pcm || !std::isfinite(pcm[2*i]) || !std::isfinite(pcm[2*i+1]))) {
                    capture->ReleaseBuffer(n);
                    Fail(Capture,"Invalid process audio buffer");
                }
                if (!bin.frames) {
                    // GetBuffer reports QPC in 100 ns units. Preserve invalid timestamps as -1.
                    bin.packetMs=(!qpc || (packetFlags&AUDCLNT_BUFFERFLAGS_TIMESTAMP_ERROR)) ?
                        -1. : (double(qpc)-double(begin))/10000.+1000.*i/rate;
                    bin.arrivalMs=arrival;
                }
                bin.flags|=packetFlags;
                bin.Add(silent ? nullptr : pcm+2*i);
                ++samples;
                if (bin.frames==framesPerBin) {
                    signals+=bin.signal;
                    rows+=bin.Row(samples-bin.frames);
                    bin={};
                }
            }
            Check(capture->ReleaseBuffer(n),Capture,"Cannot release audio packet");
            output.Write(rows);
        }
        if (samples>=UINT64(o.seconds)*rate || Clock100ns()-begin>=deadline) break;
    }
    Check(client->Stop(),Capture,"Cannot stop process loopback");
    running.stream=nullptr;
    if (bin.frames) {
        signals+=bin.signal;
        output.Write(bin.Row(samples-bin.frames));
    }
    if (!samples) Fail(NoFrames,"No process audio frames were delivered");
    if (!exited && samples<UINT64(o.seconds)*rate) Fail(ShortStream,"Process audio ended before the expected frame count");
    std::printf("pid %lu frames %llu signal_frames %llu ended_by %s\n",o.pid,samples,signals,exited?"target_exit":"duration");
    return 0;
}
} // namespace

int wmain(int argc,wchar_t** argv) {
    try { return Measure(Parse(argc,argv)); }
    catch (Exit code) { return int(code); }
}
