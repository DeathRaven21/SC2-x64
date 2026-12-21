#include "../src/moho/PrimBatcher.h"
#include "../src/moho/BatchAtlas.h"
#include "gpg/MatrixMultiply.h"
#include "gpg/RenderTargets.h"
#include "gpg/Texture.h"
#include "cd3d_probe.h"
#undef Check
#include "prim_program_probe.h"
#include "prim_render_fixture.h"

using namespace Moho;
using render_test::Expect;
namespace gal=gpg::gal;
using Vertex=TextureVertex;
using Matrix=gpg::Matrix4;
static U nv,ni,released;

struct Format final : ID3DVertexFormat {
    U GetStreamCount() const override { return 1; }
    U GetStride(U i) const override { Expect(i==0); return 24; }
    void Bind() override { std::abort(); }
};
struct VStream final : ID3DVertexStream {
    U id;
    explicit VStream(U n) : id(n) {}
    std::shared_ptr<gal::VertexBuffer> GetBuffer() const override { return {}; }
    void* Lock(U first,U count,bool append,bool discard) override {
        return render_test::Map(id,first,count,append,discard);
    }
    void Unlock() override { render_test::Unmap(id); }
};
struct VSheet final : ID3DVertexSheet {
    mutable VStream stream;
    VSheet() : stream(++nv) {}
    void Release() override { Expect(++released==stream.id); delete this; }
    ID3DVertexStream* GetStream(U index) const override { Expect(!index); return &stream; }
    U GetCount() const override { return 8192; }
    void Bind() override { render_test::Geometry(stream.id,true); }
    void Unbind() override { render_test::Geometry(stream.id,false); }
};
struct ISheet final : ID3DIndexSheet {
    U id=4+(++ni);
    void Release() override { Expect(++released==id); delete this; }
    void* Lock(U first,U count,bool append,bool discard) override {
        return render_test::Map(id,first,count,append,discard);
    }
    void Unlock() override { render_test::Unmap(id); }
    U GetCount() const override { return 12288; }
    void Bind() override { render_test::Geometry(id,true); }
    void Unbind() override { render_test::Geometry(id,false); }
};
struct Texture final : gal::Texture {
    U id;
    explicit Texture(U i) : gal::Texture({}),id(i) {}
    gal::TextureLock Lock(U,const gpg::Rect2i&,U) override { std::abort(); }
    bool Unlock(U) override { std::abort(); }
    void Bind(U stage) override { render_test::BindTexture(id,stage); }
};
struct Target final : gal::RenderTarget {
    U id;
    explicit Target(U i) : id(i) {}
    void Bind(U stage) override { render_test::BindTarget(id,stage); }
    void* GetDC() const override { std::abort(); }
};
struct Surface final : ID3DTextureSheet {
    Backing storage;
    std::shared_ptr<Texture> native;
    Surface(U w,U h,U format,bool alt=false)
        : storage(w,h,format,alt),native(std::make_shared<Texture>(storage.id)) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gal::Texture> GetTexture() const override { return native; }
    bool Lock(U& pitch,void*& data) override { return storage.Lock(pitch,data); }
    bool Unlock() override { storage.Unlock(); return true; }
};
struct Resources final : D3DDeviceServices {
    Format format;
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U w,U h,U f,bool alt) override {
        return std::make_shared<Surface>(w,h,f,alt);
    }
    ID3DVertexFormat* GetVertexFormat(U index) override { Expect(index==2); return &format; }
    ID3DVertexSheet* CreateVertexSheet(U usage,U count,ID3DVertexFormat* f) override {
        Expect(usage==1 && count==8192 && f==&format && nv<4);
        return new VSheet;
    }
    ID3DIndexSheet* CreateIndexSheet(U usage,U count) override {
        Expect(usage==1 && count==12288 && ni<4 && nv==4);
        return new ISheet;
    }
};
struct State final : gal::PipelineState {
    void Defaults() override { std::abort(); }
    void Invalidate() override { std::abort(); }
    void ClearTextures() override { render_test::ClearTextures(); }
    void ClearTexture(DWORD stage) override { render_test::ClearTexture(stage); }
    void SetWireframe(bool) override { std::abort(); }
    void SetColorWrite(bool,bool) override { std::abort(); }
    void SetFog(bool,const D3DMATRIX*,float,float,D3DCOLOR) override { std::abort(); }
    void SetClipPlane(DWORD,bool,const D3DXVECTOR3*,const D3DXVECTOR3*,const D3DXMATRIX*) override {
        std::abort();
    }
    void BeforeTechnique() override { std::abort(); }
    void AfterTechnique() override { std::abort(); }
};
struct Driver final : device_test::RendererProbe {
    std::shared_ptr<State> pipeline=std::make_shared<State>();
    std::shared_ptr<gal::PipelineState> GetPipelineState() const override { return pipeline; }
    void DrawIndexed(const gal::DrawIndexedContext& d) override {
        render_test::Draw(d.topology,d.minVertex,d.vertexCount,d.indexCount,d.firstIndex,d.baseVertex);
    }
};
struct Shaders final : program_test::Shaders {
    void SetViewProjection(const Matrix& m) override { floats::Print(m); }
    void SetProgram(int i) override { render_test::SetShader(i); }
    void SetSampler(U stage,const ShaderStates* sampler) override {
        render_test::SetSampler(stage,sampler->front().state);
    }
};

static CD3DDevice device;
static Shaders shaders;
static std::unique_ptr<BatchAtlas> atlas;
static std::unique_ptr<PrimBatcher> batch;
static std::shared_ptr<CD3DBatchTexture> raw[10];
static PrimBatcher::Sheet manual[4];
static PrimBatcher::Target targets[3];

static void Setup() {
    gal::Device::Create<Driver,Driver>(gal::DeviceContext(gal::DeviceContext::D3D9));
    device.SetResources(std::make_unique<Resources>());
    atlas=std::make_unique<BatchAtlas>(device);
    batch=std::make_unique<PrimBatcher>(device,*atlas,shaders);
    Expect(nv==4 && ni==4 && batch->Vertices().capacity()==8192 && batch->Indices().capacity()==12288);
    for (unsigned i=0;i<3;++i) manual[i]=std::make_shared<Surface>(8,8,0);
    for (unsigned i=0;i<2;++i) targets[i]=std::make_shared<Target>(i+1);
    for (unsigned i=0;i<10;++i) {
        auto [w,h,pad]=render_test::textures[i];
        auto blocks=Blocks(w,h,0x44dc10+i);
        auto data=std::make_shared<SBatchTextureData>();
        Expect(data->Assign(w,h,blocks.data(),(w+3)/4*16));
        raw[i]=std::make_shared<CD3DRawBatchTexture>(std::move(data),pad);
    }
}
static void Teardown() {
    batch.reset();
    Expect(released==8);
    atlas.reset();
    device.Broadcast({SD3DDeviceEvent::Lost,true});
    for (auto& t:raw) { Expect(t.use_count()==1); t.reset(); }
    for (auto& sheet:manual) sheet.reset();
    for (auto& target:targets) target.reset();
    Expect(!live && !render_test::locked);
    gal::Device::Destroy();
}
static void SelectName(const char* name) { batch->Select(name); }
static void Override(const char* name,bool yuv) { batch->Override(name,yuv); }
static void SetSlot(U index,U id,bool indexed) {
    if (indexed) batch->SetSheet(index,manual[id]);
    else batch->SetSheet(manual[id]);
}
static void SetTarget(U id) { batch->SetTarget(targets[id]); }
static void ReleaseTextures() { batch->ReleaseTextures(); }
static void RawTexture(U id) { static_cast<IGlyphRenderer&>(*batch).SetTexture(raw[id]); }
static void Flush() { batch->Flush(); }
static void Status() {
    render_test::Summary(batch->Programs().Name().c_str(),batch->Programs().Program(),
                         U(batch->Vertices().size()),U(batch->Indices().size()));
}
static void Issue(unsigned mode,const Vertex* v) {
    switch (mode) {
    case 0: static_cast<IGlyphRenderer&>(*batch).DrawQuad(v[0],v[1],v[2],v[3]); break;
    case 1: batch->DrawTriangle(v[0],v[1],v[2]); break;
    case 2: batch->DrawLine(v[0],v[1]); break;
    case 3: batch->DrawPoint(v[0]); break;
    }
}
static void SetMatrices(U mode,const Matrix& a,const Matrix& b) {
    if (mode==0) batch->SetView(a);
    if (mode==1) batch->SetProjection(b);
    if (mode==2) batch->SetTransforms(a,b);
}

static void Multiply(const Matrix& a,const Matrix& b) {
    floats::Print(gal::MultiplyMatrices(a,b));
}

#include "primrender_script.inc"
int main(int argc,char** argv) { return Exercise(argc>1?std::atoi(argv[1]):1024); }
