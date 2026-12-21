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
int main(int argc,char** argv) {
    return ExerciseDevice9(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
}
