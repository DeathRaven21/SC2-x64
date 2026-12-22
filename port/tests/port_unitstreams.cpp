#include "unitstreams_fixture.h"
#include "../src/moho/UnitStreams.h"
#include "gpg/GraphicsBuffer.h"

namespace streams {
using namespace Moho;
using namespace gpg::gal;
struct Buffer final : VertexBuffer {
    Bytes storage;
    explicit Buffer(const VertexBufferContext& c):VertexBuffer(c),storage(c.count,c.stride) {}
    void* Lock(U offset,U size,U flags) override { return storage.Lock(offset,size,flags); }
    void Unlock() override { storage.Unlock(); }
};
struct Probe final : Device {
    mutable DeviceContext context;
    void Initialize(const DeviceContext&) {}
    const DeviceContext& GetContext() const override {
        context.api=DeviceContext::API(api);
        context.supportsInstancing=true;
        return context;
    }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) override {
        Check(c.type==3 && c.usage==2 && !c.flag);
        return std::make_shared<Buffer>(c);
    }
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned) override { std::abort(); }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext&) override { std::abort(); }
    std::shared_ptr<Effect> CreateEffect(const EffectContext&) override { std::abort(); }
    std::shared_ptr<Texture> CreateTexture(const TextureContext&) override { std::abort(); }
    std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) override { std::abort(); }
    std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) override { std::abort(); }
    std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) override { std::abort(); }
    std::shared_ptr<Query> CreateQuery(const QueryContext&) override { std::abort(); }
};
struct Native {
    static void Setup() { Device::Create<Probe,Probe>(DeviceContext(DeviceContext::D3D9)); }
    static void Finish() { Device::Destroy(); }
    Probe& device=*static_cast<Probe*>(Device::GetInstance());
    std::shared_ptr<RScmResource> source;
    draw::UnitStreams streams;
    std::vector<UserMesh> objects;
    std::vector<const UserMesh*> entries;
    std::vector<bool> active;
    explicit Native(const Sample& s) : objects(s.Count(1)) {
        source=RScmResource::Create("group.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(source));
        entries.reserve(objects.size());
        for (U i=0;i<s.materials;++i) active.push_back(s.AnimatedUV(i));
        device.context.maxPrimitiveCount=s.maxTriangles;
    }
    void Submit(const Sample& s,U frame) {
        entries.clear();
        for (U i=0;i<s.Count(frame);++i) {
            Instance v(frame,i,s.rows);
            auto& m=objects[i];
            m.resource=source;
            m.sections.resize(s.materials);
            m.capacityStep=int(s.step);
            m.tick=frame/2;
            m.fraction=s.Fraction(frame);
            m.health=v.health;
            m.effect=v.effect;
            m.scale=v.scale;
            if (!s.animated) {
                auto scale=v.Scale();
                m.body=UserMesh::Body{{scale[0],scale[1],scale[2]},source};
            }
            std::memcpy(&m.transform,v.root,sizeof v.root);
            m.manipulators.resize(v.count,{});
            for (U j=0;j<v.count;++j)
                std::memcpy(&m.manipulators[j],&v.uv[j],sizeof(UV));
            for (unsigned j=0;j<2;++j) {
                m.lights[j].reset();
                if (j>=s.Lights(frame)) continue;
                auto& light=m.lights[j].emplace();
                auto& src=v.lights[j];
                std::memcpy(&light.position,src.position,sizeof src.position);
                light.radius=src.radius;
                light.index=std::uint8_t(src.index);
            }
            m.palette.resize(s.rows);
            std::memcpy(m.palette.data(),v.palette.data(),s.rows*48);
            entries.push_back(&m);
        }
        Check(streams.Prepare(device,entries,active,s.animated,s.Lights(frame)));
        Check(streams.count==entries.size() && streams.bones==(s.animated?s.rows:1));
        Check(streams.uv.size()==s.materials && streams.instances);
        for (U i=0;i<s.materials;++i) Check(bool(streams.uv[i])==s.AnimatedUV(i));
        std::printf(" p%u/%u/%u ",streams.count,streams.capacity,streams.perBatch);
        Words(streams.palette.data(),streams.palette.size()*48);
        // With lighting suppressed the same range uses the previous upload.
        Check(streams.Prepare(device,entries,active,s.animated,0));
        if ((s.rotations>2 && frame==4) || frame+1==s.rotations) {
            const auto bones=streams.bones;
            const auto* staging=streams.palette.data();
            streams.Reset();
            Check(!streams.capacity && !streams.count && !streams.perBatch);
            Check(!streams.instances && streams.uv.empty() && streams.bones==bones);
            Check(streams.palette.data()==staging);
        }
    }
};
} // namespace streams

int main(int argc,char** argv) { return streams::Run<streams::Native>(argc,argv); }
