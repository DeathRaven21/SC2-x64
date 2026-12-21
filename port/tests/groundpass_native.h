#pragma once
#include "../src/moho/GroundDecals.h"
#include "../src/moho/DecalBuffer.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/VertexFormat.h"
#include "groundpass_fixture.h"

namespace groundpass {
using namespace Moho;
using namespace gpg::gal;
struct Pixel final : Texture {
    U id;
    explicit Pixel(U i):Texture(TextureContext{}),id(i) {}
    TextureLock Lock(U,const gpg::Rect2i&,U) override { return {}; }
    bool Unlock(U) override { return false; }
    void Bind(U stage) override { Event({33,id,stage}); }
};
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U i):id(i) {}
    gpg::Vector3 GetSize() const override { return {}; }
    bool IsReady() const override { return Ready(id); }
    std::shared_ptr<Texture> GetTexture() const override {
        Event({32,id});
        return std::make_shared<Pixel>(id);
    }
};
struct Library final : ID3DDeviceResources,ShaderBindings {
    std::vector<U> units[14];
    ShaderStates samplers[14];
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        return LoadDeferredTexture(name,watcher,fallback);
    }
    std::shared_ptr<ID3DTextureSheet> LoadDeferredTexture(const char* name,
            ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && fallback);
        return std::make_shared<Sheet>(Path(name));
    }
    int GetProgram(const std::string& file,const std::string& name,const ShaderDefines& defs,
                   const std::string& state,U type,bool a,bool b) override {
        for (auto& d:defs) { Text(d.first.c_str());Text(d.second.c_str()); }
        return Program(file.c_str(),name.c_str(),state.c_str(),type,a,b);
    }
    ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        auto s=Slot(id,name.c_str(),sampler.c_str());
        Check(s<14);
        for (U i=0;i<Count(s);++i) units[s].push_back(Stage(s,i));
        return {units+s,samplers+s};
    }
    void SetProgram(int id) override { Event({30,U(id)}); }
    void SetSampler(U stage,const ShaderStates* s) override { Event({31,stage,U(s-samplers)}); }
    void SetViewProjection(const gpg::Matrix4& m) override { Bytes(&m,64); }
};
template<class Base> struct Memory final : Base {
    Buffer data;
    Memory(const typename Base::Context& c,U kind,U stride):Base(c),data(kind,c.count,stride) {}
    void* Lock(U pos,U size,U flags) override { return data.Lock(pos,size,flags); }
    void Unlock() override { data.Unlock(); }
};
struct Color final : RenderTarget {
    U id;
    explicit Color(U i):id(i) {}
    void Bind(U) override { std::abort(); }
    void* GetDC() const override { return nullptr; }
};
struct Depth final : DepthStencilTarget {
    void Bind(U) override { std::abort(); }
};
struct Probe final : Device {
    DeviceContext context{DeviceContext::D3D9};
    int next=1;
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override { return context; }
    std::shared_ptr<VertexFormat> GetVertexFormat(U type) override {
        Event({35,type});
        return std::make_shared<VertexFormatD3D9>(type,nullptr);
    }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) override {
        Check(c.type==1 && c.usage==1 && !c.flag);
        return std::make_shared<Memory<VertexBuffer>>(c,2,c.stride);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) override {
        Check((c.format==1 || c.format==2) && c.usage==1 && !c.flag);
        return std::make_shared<Memory<IndexBuffer>>(c,1,c.format*2);
    }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext& c) override {
        Check(c.asTexture);
        Event({34,c.width,c.height,c.format});
        return std::make_shared<Color>(1+(next++-1)%2);
    }
    void GetViewport(Viewport& v) { v={0,0,1280,720,0,1}; }
    void SetOutput(const OutputContext& c) override {
        Event({36,static_cast<Color*>(c.colors[0].get())->id,static_cast<Color*>(c.colors[1].get())->id,
               c.depth ? 3u : 0u,c.option28,c.option2c});
        Device::SetOutput(c);
    }
    void Clear(bool a,bool b,bool c,U color,float z,U mask) {
        Event({37,a,b,c,color,floats::Bits(z),mask});
    }
    void SetLayout(std::shared_ptr<VertexFormat> f) { Event({38,f->Type()}); }
    void SetIndexBuffer(std::shared_ptr<IndexBuffer> p) { Check(bool(p));Event({39}); }
    void SetVertexBuffer(U stream,std::shared_ptr<VertexBuffer> p,U freq,U start) {
        Check(bool(p));Event({40,stream,freq,start});
    }
    Probe* GetPipelineState() { return this; }
    void ClearTexture(U stage) { Event({33,0,stage}); }
    void DrawIndexed(const DrawIndexedContext& c) {
        Event({41,c.topology,c.minVertex,c.vertexCount,c.indexCount,c.firstIndex,U(c.baseVertex)});
    }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};
struct Native {
    const Sample& sample;
    std::vector<TerrainVertex> data;
    std::vector<TerrainMesh::Chunk> chunks;
    Probe renderer;
    Library library;
    draw::GroundDecalPass pass;
    Native(const Sample& s):sample(s),data(s.vertices.size()) {
        std::memcpy(data.data(),s.vertices.data(),sizeof(TerrainVertex)*data.size());
        auto& tree=chunks.emplace_back(40,12,10).tree;
        tree.mesh={s.indices.data(),s.indices.size(),data.data(),data.size(),sizeof(TerrainVertex)};
        tree.root=std::make_unique<draw::Geometree::Node>();
        auto& node=*tree.root;
        node.box={{-3,-1,-3},{3,1,3}};
        node.renderLeaf=node.collisionLeaf=1;
        node.minVertex=node.firstIndex=0;
        node.maxVertex=8;
        node.triangles=8;
        renderer.Device::SetOutput({OutputContext::Color{},std::make_shared<Depth>(),~0u,~0u});
    }
    void Update(const std::vector<Decal>& items,std::vector<U>& removed,int tick) {
        std::vector<SDecalInfo> added(items.size());
        for (U i=0;i<items.size();++i) {
            auto& item=items[i];
            auto& info=added[i];
            info.mPosition=item.pos;info.mSize=sample.size;info.mRotation=sample.rotation;
            info.mSortOrder=item.order;info.mExpires=item.expires;info.mId=item.id;
            if (item.mask&1) info.mTextures[0]="D.DDS";
            if (item.mask&2) info.mTextures[1]="N.dds";
        }
        Check(pass.Update(added,removed,tick,data,chunks,renderer,library));
    }
    U Project(gpg::Plane* planes,draw::GroundDecalAtlas* atlas=nullptr,bool dynamic=true) {
        draw::Camera camera;
        camera.world.Reset();
        auto& list=camera.world.planes;
        list.InsertRange(list.mStart,planes,planes+6);
        camera.world.Rebuild();
        std::memset(&camera.matrices.viewProjection,0,64);
        std::memcpy(&camera.matrices.viewProjection,&trial,4);
        draw::TerrainTargets inputs{};
        bool visible=pass.Project(camera,0,inputs,renderer,library,atlas,&library,dynamic);
        Check(pass.Good() && bool(inputs.decalDiffuse)==visible && bool(inputs.decalNormal)==visible);
        Check(visible==(pass.Counts().visible || (atlas && !atlas->Ranges().empty())));
        return visible;
    }
};
} // namespace groundpass
