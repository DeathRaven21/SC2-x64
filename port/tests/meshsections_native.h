#pragma once
#include "cd3d_probe.h"
#undef Check
#include "meshsections_fixture.h"
#include "scm_fixture.h"
#include "UnitDraw.h"
#include "ShaderPrograms.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/MeshFormatter.h"
#include "gpg/VertexFormat.h"

namespace meshsections {
using namespace Moho;
namespace gal=gpg::gal;
struct VertexFormat final : gal::VertexFormat {
    explicit VertexFormat(U type) { type_=type; }
};
template<class Base> struct Storage final : Base {
    std::vector<char> bytes;
    Storage(const typename Base::Context& c,U size):Base(c),bytes(size) {}
    void* Lock(U offset,U n,U) override {
        Check(offset<=bytes.size() && n<=bytes.size()-offset);
        return bytes.data()+offset;
    }
    void Unlock() override {}
};
struct Renderer final : device_test::RendererProbe {
    std::vector<U> order;
    std::shared_ptr<gal::VertexFormat> GetVertexFormat(U type) override {
        return std::make_shared<VertexFormat>(type);
    }
    std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext& c) override {
        return std::make_shared<Storage<gal::VertexBuffer>>(c,c.count*c.stride);
    }
    std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext& c) override {
        return std::make_shared<Storage<gal::IndexBuffer>>(c,c.count*2);
    }
    bool SetLayout(std::shared_ptr<gal::VertexFormat> format) override { return bool(format); }
    void SetVertexBuffer(U,std::shared_ptr<gal::VertexBuffer> buffer,U,U) override { Check(bool(buffer)); }
    void SetIndexBuffer(std::shared_ptr<gal::IndexBuffer> buffer) override { Check(bool(buffer)); }
    void DrawIndexed(const gal::DrawIndexedContext& d) override { order.push_back(d.firstIndex); }
};
struct Shaders final : ShaderPrograms {
    bool Compile(Variant&,bool) override { std::abort(); }
    void Activate(Variant&) override { std::abort(); }
    void Load() override { std::abort(); }
    int GetProgram(const std::string&,const std::string&,const ShaderDefines&,const std::string&,
                   U,bool,bool) override { return 1; }
    ShaderBinding GetBinding(int,const std::string&,const std::string&) override { return {}; }
    void SetProgram(int program) override { Check(program==1); }
};
struct Resources final : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        std::abort();
    }
};

// Run the actual upload, preparation, sort and submission around an inert
// renderer. Several layouts share one instance stream. The depth and color
// sets do not have their materials in the same order.
inline void Submission(Renderer& renderer) {
    Shaders shaders;
    Resources resources;
    RMeshBlueprintLOD lod;
    lod.mMaterialSets.resize(2);
    auto& first=lod.mMaterialSets[0].mMaterials;
    auto& second=lod.mMaterialSets[1].mMaterials;
    first.resize(3);
    second.resize(3);
    first[0].mShaderMacros="Z_PASS";
    first[2].mShaderMacros="ANIM_UVR";
    second[0].mShaderMacros="ANIM_UVR";
    second[2].mShaderMacros="MAX_DEPTH";
    UserMesh model;
    model.body=UserMesh::Body{{1,1,1},{},false};
    model.lod=&lod;
    scmtest::Generate(3);
    auto& bytes=scmtest::file;
    model.resource=RScmResource::Create("/unit.scm",gpg::CopyMemBuffer(bytes.data(),U(bytes.size())));
    Check(model.resource && model.resource->Header().indices>=9);
    for (U i=0;i<3;++i)
        model.sections.push_back({{0,1,3*i,0,model.resource->Header().vertices},&second[i]});
    std::vector<const UserMesh*> group{&model};
    draw::UnitDraw draw;
    U calls=0;
    Check(draw.Prepare(renderer,shaders,resources,{},group,2));
    Check(draw.Ready() && draw.DrawAll(renderer,shaders,{},calls));
    Check(calls==3 && renderer.order==std::vector<U>{6,3,0});
    draw::UnitInputs depth;
    depth.depth=true;
    Check(draw.DrawAll(renderer,shaders,depth,calls));
    Check(calls==5 && renderer.order==std::vector<U>{6,3,0,3,6});
    Check(draw.Prepare(renderer,shaders,resources,{},group,2));
    model.sections.resize(1);
    Check(draw.Prepare(renderer,shaders,resources,{},group));
    Check(draw.DrawAll(renderer,shaders,{},calls));
    Check(calls==6 && renderer.order.back()==0);
}
inline void CheckSubmission() {
    gal::DeviceContext context(gal::DeviceContext::D3D9);
    context.maxPrimitiveCount=100000;
    context.supportsInstancing=true;
    auto* device=gal::Device::Create<Renderer,Renderer>(context);
    Submission(*static_cast<Renderer*>(device));
    gal::Device::Destroy();
}
} // namespace meshsections
