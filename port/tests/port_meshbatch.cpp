#include "meshbatch_fixture.h"
#include "MeshBatch.h"
#include "MeshSettings.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/Log.h"
#include "gpg/MeshFormatter.h"

namespace meshbatch {
using namespace Moho;
using namespace gpg::gal;

template<class Base> struct Buffer final : Base {
    Data bytes;
    Buffer(const typename Base::Context& c,unsigned size):Base(c),bytes(size) { ++uploaded; }
    void* Lock(U offset,U size,U flags) override {
        Check(!offset && !size && !flags);
        return bytes.data();
    }
    void Unlock() override {}
};
struct Probe final : Device {
    mutable DeviceContext context;
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override {
        context.api=DeviceContext::API(api);
        context.supportsInstancing=supported;
        context.maxPrimitiveCount=limit;
        return context;
    }
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned) override { return {}; }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) override {
        return std::make_shared<Buffer<VertexBuffer>>(c,c.count*c.stride);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) override {
        return std::make_shared<Buffer<IndexBuffer>>(c,c.count*2);
    }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};
struct Native final : gpg::LogTarget {
    std::shared_ptr<RScmResource> models[3];
    static void Setup() {
        Device::Create<Probe,Probe>(DeviceContext(DeviceContext::D3D9));
    }
    static void Finish() { Device::Destroy(); }
    Native() {
        MeshFormatter::hardwareInstancing=enabled;
        draw::MeshSettings::showBoneWeights=(trial&2)!=0;
        gpg::GetLogBuffer()->AddTarget(this);
        for (U i=0;i<2;++i) {
            GenerateModel(i);
            models[i]=RScmResource::Create(paths[i],gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
            Check(bool(models[i]));
        }
    }
    void OnMessage(int category,const std::string& line,const std::vector<std::string>&,int) override {
        Check(category==1);
        std::printf(" [%s]",line.c_str());
    }
    void Create(bool present,U primary,U geometry) {
        Mesh::Level level;
        level.primary=models[primary];
        level.geometry=models[geometry];
        auto batch=draw::MeshBatch::Create(present?&level:nullptr);
        if (!batch) { std::printf(" -"); return; }
        Check(batch->geometry==level.geometry && batch->geometry->Uploaded());
        Check(!level.primary || level.primary->Uploaded());
        U stats[]{batch->vertices,batch->indices,batch->triangles,batch->usedBones,
                  batch->unusedBones,batch->staticLimit,batch->skinnedLimit};
        Status(stats,batch->boneMap.data(),unsigned(batch->boneMap.size()));
        batch->Reset();
        Check(!batch->streams.capacity && !batch->streams.count);
    }
};
} // namespace meshbatch

int main(int argc,char** argv) { return meshbatch::Run<meshbatch::Native>(argc,argv); }
