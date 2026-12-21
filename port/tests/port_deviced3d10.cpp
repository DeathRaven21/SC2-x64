#include "deviced3d10_fixture.h"
#include "gpg/DeviceD3D10.h"
#include "gpg/DeviceD3D9.h"
#include "renderer_calls.h"
#include "renderer_transfer.h"
using namespace device10;

static void Apply(const DeviceContext& input) {
    DeviceCalls10 calls;
    calls.modules={builtin10::Load,Lookup,Unload};
    calls.cursor.setCursor=Cursor;
    std::shared_ptr<PipelineState> pipeline;
    auto* r=Device::Create(input,DeviceCalls9{},calls);
    Check(r && Device::IsReady() && Device::GetInstance()==r);
    auto& d=dynamic_cast<DeviceD3D10&>(*r);
    Check(d.GetDiagnostics().empty() && !d.GetThreadId());
    d.Reset(input); d.Reset();
    DumpContext(d.GetContext());
    pipeline=d.GetPipelineState();
    if (!error) {
        Check(d.Native()==&d10 && pipeline && pipeline.use_count()==2);
        CheckRendererCalls(*r,true,heads-1);
        transfer_probe::Validate10(*r,d10,v10);
        auto& head=r->GetHeadOutput(heads-1);
        Check(&head==&std::as_const(d).GetHeadOutput(heads-1));
        d.SetOutput(head);
        d.Present(quality);
    } else Check(!d.Native() && !pipeline);
    if (scenario&1) pipeline.reset();
    Device::Destroy();
    Check(!Device::IsReady() && !Device::GetInstance());
}
// These error paths dereference missing objects in the original. Check them
// on the native device only, before starting the comparable transcript.
static U loaded, freed;
static HMODULE WINAPI MockLoad(const char*) { return reinterpret_cast<HMODULE>(uintptr_t(++loaded)); }
static HMODULE WINAPI NoModule(const char*) { return nullptr; }
static BOOL WINAPI MockFree(HMODULE m) { Check(m!=nullptr); ++freed; return TRUE; }
static HCURSOR WINAPI QuietCursor(HCURSOR c) { Check(!c); return nullptr; }
static HRESULT STDMETHODCALLTYPE NoAdapters(IDXGIFactory*,UINT,IDXGIAdapter**) { return DXGI_ERROR_NOT_FOUND; }
static ULONG STDMETHODCALLTYPE ReleaseFactory(IDXGIFactory* f) { Check(f==&factory); return 0; }
static HRESULT WINAPI NewFactory(REFIID,void** out) { *out=&factory; return S_OK; }
static FARPROC WINAPI NoFunction(HMODULE,const char*) { return nullptr; }
static FARPROC WINAPI Function(HMODULE,const char*) {
    return reinterpret_cast<FARPROC>(reinterpret_cast<void*>(NewFactory));
}
static void InvalidStartup() {
    fv.EnumAdapters=NoAdapters;
    fv.Release=ReleaseFactory;
    DeviceCalls10 api;
    api.cursor.setCursor=QuietCursor;
    for (U i=0;i<3;++i) {
        api.modules={i ? MockLoad : NoModule, i==2 ? Function : NoFunction,MockFree};
        DeviceD3D10 device(api);
        device.Initialize(DeviceContext(DeviceContext::D3D10));
        Check(device.Native()==nullptr && !device.GetPipelineState());
        Check(device.GetContext().api==DeviceContext::None);
        device.Shutdown();
        Check(loaded==i*3 && freed==loaded);
    }
    FrameCommands10(nullptr).Present({nullptr},0);
}
int main(int argc,char** argv) {
    Check(!Device::Create(DeviceContext{}));
    InvalidStartup();
    return device10::Run(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
}
