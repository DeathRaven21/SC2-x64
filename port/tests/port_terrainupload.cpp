#include "gpg/Bdf.h"
#include "../src/moho/TerrainBuffers.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/VertexFormat.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "terrain_surface_native.h"

namespace terraingpu {
using namespace gpg::gal;
static U failure=0;
template<class Base,U Kind> struct Buffer final : Base {
    explicit Buffer(const typename Base::Context& c):Base(c) {}
    void* Lock(U offset,U size,U flags) override {
        return failure==Kind+3 ? nullptr : terraingpu::Lock(Kind,offset,size,flags);
    }
    void Unlock() override { terraingpu::Unlock(Kind); }
    ~Buffer() override { Drop(Kind); }
};
struct Probe final : Device {
    DeviceContext context{DeviceContext::D3D9};
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override { return context; }
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned type) override {
        events.push_back(type);
        Check(type==Layout);
        if (failure==6) return {};
        return {new VertexFormatD3D9(failure==7?1:type,nullptr),
                [](VertexFormat* p){ Drop(Layout);delete p; }};
    }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) override {
        Check(c.type==1 && c.usage==1 && !c.flag);
        if (failure==VB) return {};
        InitBuffer(VB,c.count,c.stride);
        return std::make_shared<Buffer<VertexBuffer,VB>>(c);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) override {
        Check(c.format==2 && c.usage==1 && !c.flag);
        if (failure==IB) return {};
        InitBuffer(IB,c.count,4);
        return std::make_shared<Buffer<IndexBuffer,IB>>(c);
    }
    void SetIndexBuffer(std::shared_ptr<IndexBuffer> index) {
        Check(bool(index)); calls.push_back(15);
    }
    void SetVertexBuffer(U stream,std::shared_ptr<VertexBuffer> v,U frequency,U start) {
        Check(v && !stream && frequency==1 && !start); calls.push_back(16);
    }
    void SetLayout(std::shared_ptr<VertexFormat> f) {
        Check(f && f->Type()==Layout); calls.push_back(17);
    }
    Probe* GetPipelineState() { return this; }
    void ClearTexture(U stage) { Bound(0,stage); }
    void DrawIndexed(const DrawIndexedContext& c) {
        Draw(c.topology,c.minVertex,c.vertexCount,c.indexCount,c.firstIndex,c.baseVertex);
    }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};
struct Scene {
    Moho::TerrainMesh& mesh;
    Moho::TerrainRenderData& gpu;
    Probe& renderer;
    Library& library;
    Moho::draw::TerrainLights tree;
    Moho::draw::TerrainLight entries[2]{};
    void AddLights() {
        for (unsigned i=0;i<2;++i) {
            auto& light=lights[i];
            entries[i]={light.position,light.direction,light.ramp,light.radius,light.enabled!=0};
            tree.Add(entries[i],boxes[i]);
        }
    }
    bool Cull(const Moho::draw::Camera& camera,Vector3 center,U view,bool& reflect) {
        return mesh.Cull(camera,center,view,reflect);
    }
    struct Color final : RenderTarget {
        U id;
        explicit Color(U i):id(i) {}
        void Bind(U stage) override { Bound(id,stage); }
        void* GetDC() const override { return nullptr; }
    };
    struct Depth final : DepthStencilTarget {
        void Bind(U stage) override { Bound(1007,stage); }
    };
    void Render(const Moho::draw::Camera& camera,U view,U phase,bool water,bool blend,U mask) {
        Color a(1000),b(1001),s(1002),d(1003),f(1004),r(1005),w(1006);
        Depth shadow;
        Moho::draw::TerrainTargets targets{
            Has(mask,0)?&a:nullptr,Has(mask,1)?&b:nullptr,Has(mask,2)?&s:nullptr,
            Has(mask,2)&&Has(mask,7)?&shadow:nullptr,Has(mask,3)?&d:nullptr,
            Has(mask,4)?&f:nullptr,Has(mask,5)?&r:nullptr,Has(mask,6)?&w:nullptr
        };
        using Layer=Moho::draw::TerrainLayer;
        Layer layer{view,Moho::draw::TerrainPhase(phase),water,blend,targets};
        switch (phase) {
        case 6:layer=Layer::Depth(view,water,Has(mask,0),Has(mask,1),targets.fogIntel);break;
        case 7:layer=Layer::Opaque(view,targets);break;
        case 8:layer=Layer::Blended(view);break;
        case 9:layer=Layer::Water(targets);break;
        }
        Check(DrawTerrain(renderer,library,library,gpu,mesh,camera,layer,serial%5?&tree:nullptr));
    }
};
struct Native {
    static void Publish(File& file) {
        auto mesh=Moho::TerrainMesh::Load(file);
        Check(mesh!=nullptr);
        Probe device;
        Library library;
        Moho::TerrainRenderData gpu;
        Check(gpu.Upload(*mesh,device,library,library));
        Check(gpu.geometry.Format() && gpu.geometry.Vertices() && gpu.geometry.Indices());
        Check(gpu.surfaces.size()==mesh->Chunks().size());
        for (unsigned i=0;i<gpu.surfaces.size();++i)
            library.Trace(gpu.surfaces[i],mesh->Chunks()[i].material);
        Scene scene{*mesh,gpu,device,library,Moho::draw::TerrainLights{}};
        Draws<Moho::draw::Camera>(serial,scene);
    }
    static void Ranges(U* words,U n,U first,U last) {
        using Range=Moho::TerrainMesh::Range;
        static_assert(sizeof(Range)==16);
        std::vector<Range> ranges;
        ranges.reserve(n+1);
        ranges.resize(n);
        if (n) std::memcpy(ranges.data(),words,n*sizeof(Range));
        auto pos=ranges.erase(ranges.begin()+first,ranges.begin()+last);
        Check(pos==ranges.begin()+first && ranges.size()==n+first-last);
        for (const auto& range:ranges) Print(range);
        ranges.clear();
        Check(ranges.capacity()>=n+1);

        std::vector<const U*> lights;
        lights.reserve(n+1);
        for (U j=0;j<n;++j) lights.push_back(words+j);
        Print(U(lights.empty()));
        for (auto* light:lights) Print(*light);
    }
    static void Axis(U value) {
        Print(Moho::DecodeTerrainAxis(value));
        U packed[2]{};
        Moho::PackTerrainAxis(reinterpret_cast<uint8_t*>(packed),value);
        Print(packed);
    }
};
static void Retry() {
    Reader reader;
    terrainview::Generate(reader,0);
    File file(reader);
    std::int64_t ticks=0;
    U bytes=0;
    Check(!file.Load("terrain",ticks,bytes));
    auto mesh=Moho::TerrainMesh::Load(file);
    Check(mesh!=nullptr);
    Probe device;
    Moho::TerrainBuffers gpu;
    for (unsigned pass=0;pass<2;++pass) {
        auto f=gpu.Format();
        auto v=gpu.Vertices();
        auto i=gpu.Indices();
        for (auto fail:{1u,2u,4u,5u,6u,7u}) {
            failure=fail;
            Check(!gpu.Upload(*mesh,device));
            Check(gpu.Format()==f && gpu.Vertices()==v && gpu.Indices()==i);
        }
        failure=0;
        Check(gpu.Upload(*mesh,device));
        Check(gpu.Format()!=f && gpu.Vertices()!=v && gpu.Indices()!=i);
    }
}
} // namespace terraingpu

int main(int argc,char** argv) {
    terraingpu::Retry();
    return terraingpu::Run<terraingpu::Native>(argc,argv);
}
