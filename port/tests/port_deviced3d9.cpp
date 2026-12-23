#include "deviced3d9_fixture.h"
#include "gpg/DeviceD3D9.h"
#include "renderer_calls.h"
#include "renderer_transfer.h"

static DeviceCalls9 Calls() {
    return {Open9,Thread,{VertexName,PixelName},
            {nullptr,nullptr,nullptr,nullptr,nullptr},{nullptr,nullptr,nullptr},
            {nullptr,nullptr,nullptr,nullptr,nullptr},transfer_probe::Load,transfer_probe::Filter};
}

static void FormatCopies(DeviceD3D9& d) {
    std::vector<std::shared_ptr<VertexFormat>> v;
    for (U i=0;i<4;++i) v.push_back(d.GetVertexFormat(i));
    v.reserve(VertexFormat::Count);
    v.insert(v.begin()+1,v[2]);
    v.insert(v.end(),v[1]);
    for (const auto& f : v) {
        Word(f->Type());
        Word(U(f.use_count()));
    }
}
static void Inspect(DeviceD3D9& d) {
    Word(d.GetThreadId());
    DumpContext(d.GetContext());
    for (const auto& s : d.GetDiagnostics()) std::puts(s.c_str());
    std::vector<DisplayMode> modes;
    d.GetDisplayModes(primary,modes);
    for (const auto& mode : modes) floats::Print(mode);
    auto pipeline=d.GetPipelineState();
    Word(U(pipeline.use_count()));
    Check(bool(pipeline)==bool(d.Native()));
    if (!pipeline) return;
    CheckRendererCalls(d,false,heads-1);
    transfer_probe::Validate9(d,device,dv);
    FormatCopies(d);
    Check(d.Native()==&device && d.Transfer().device==&device && !d.Export().create);
    Word(U(d.Test()));
    for (U i=0;i<heads;++i) d.SetOutput(d.GetHeadOutput(i));
    Renderer& renderer=d;
    Check(renderer.SetLayout(d.GetVertexFormat(seed%19)));
    if (scenario!=10) {
        renderer.BeginScene();
        renderer.EndScene();
        renderer.Present(0);
    }
}
static void Apply(const DeviceContext& initial,const DeviceContext& replacement) {
    DeviceD3D9 d(Calls());
    Inspect(d);
    d.Initialize(initial);
    Inspect(d);
    if (!d.Native()) return;
    {
        auto old=d.GetPipelineState();
        heads=replacement.HeadCount();
        d.Reset(replacement);
        Check(old!=d.GetPipelineState() && old.use_count()==1);
    }
    Inspect(d);
    d.Reset();
    Inspect(d);
    if (seed&0x80) {
        heads=initial.HeadCount();
        d.Initialize(initial);
        Inspect(d);
    }
    if (seed&0x40) {
        d.Shutdown();
        Inspect(d);
    }
}
// The PC comparison above intentionally observes the behavior of Reset
// even on failure. The interactive window also needs a checked retry path.
namespace {
unsigned retries=0;
D3DPRESENT_PARAMETERS original{};
HRESULT STDMETHODCALLTYPE LoseFirst(Driver9* d,D3DPRESENT_PARAMETERS* p) {
    Check(d==&device);
    if (!retries++) {
        original=*p;
        p->BackBufferWidth=p->BackBufferHeight=p->BackBufferCount=0;
        return D3DERR_DEVICELOST;
    }
    Check(original.BackBufferWidth==p->BackBufferWidth && original.BackBufferHeight==p->BackBufferHeight &&
          original.BackBufferCount==p->BackBufferCount && original.hDeviceWindow==p->hDeviceWindow &&
          original.MultiSampleType==p->MultiSampleType && original.PresentationInterval==p->PresentationInterval);
    return S_OK;
}
HRESULT STDMETHODCALLTYPE MissingDepth(Driver9*,UINT,UINT,D3DFORMAT,D3DMULTISAMPLE_TYPE,DWORD,BOOL,
                                        Surface9** out,HANDLE*) {
    *out=nullptr;
    return E_FAIL;
}
void CheckRecovery(const DeviceContext& initial,const DeviceContext&) {
    DeviceD3D9 d(Calls());
    Check(d.TryReset()==D3DERR_INVALIDCALL);
    d.Initialize(initial);
    Check(d.Native()==&device && d.GetPipelineState());
    dv.Reset=LoseFirst;
    auto counts=sampleCalls;
    seed^=2;
    Check(d.TryReset()==D3DERR_INVALIDCALL && !retries && d.GetPipelineState());
    seed^=2;
    Check(d.TryReset()==D3DERR_DEVICELOST && retries==1 && !d.GetPipelineState() && sampleCalls==counts);
    Check(d.TryReset()==S_OK && retries==2 && d.GetPipelineState() && sampleCalls>counts);
    d.BeginScene();
    d.EndScene();
    d.Present(0);
    dv.CreateDepthStencilSurface=MissingDepth;
    Check(d.TryReset()==E_FAIL);
    dv.CreateDepthStencilSurface=Depth9;
    Check(d.TryReset()==S_OK);
    scenario=10; // No event query for EndScene.
    Check(d.TryReset()==E_FAIL);
    scenario=0;
    Check(d.TryReset()==S_OK && retries==6);
    dv.Reset=Reset9;
    std::puts("Checked reset handled wrong thread, lost device, changed parameters, depth and query failures");
}
}
int main(int argc,char** argv) {
    if (argc==2 && std::strcmp(argv[1],"--check-reset")==0) return ExerciseDevice9(1,CheckRecovery);
    return ExerciseDevice9(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
}
