#include "rangegpu_fixture.h"
#include "../src/moho/RangeRenderer.h"
#include "../src/moho/BloomRenderer.h"
#include "gpg/GraphicsBuffer.h"
#include "gpg/VertexFormat.h"
#include "gpg/RenderTargets.h"

namespace rangegpu {
using namespace Moho;
namespace gal=gpg::gal;
struct Layout : gal::VertexFormat {};
struct Format : ID3DVertexFormat {
    U GetStreamCount() const override { return 1; }
    U GetStride(U) const override { return 32; }
    void Bind() override { std::abort(); }
};
template<class Base>
struct Buffer : Base {
    U id;
    Buffer(const typename Base::Context& c,U id):Base(c),id(id) {}
    void* Lock(U offset,U count,U flags) override { return data.Lock(id,offset,count,flags); }
    void Unlock() override { data.Unlock(id); }
};
struct Stream : ID3DVertexStream {
    std::shared_ptr<gal::VertexBuffer> GetBuffer() const override { std::abort(); }
    void* Lock(U first,U count,bool overwrite,bool discard) override {
        return data.Lock(2,first,count,2*overwrite+discard);
    }
    void Unlock() override { data.Unlock(2); }
};
struct Sheet : ID3DVertexSheet {
    mutable Stream stream;
    ~Sheet() override { rangegpu::Release(); }
    U GetCount() const override { return 4; }
    ID3DVertexStream* GetStream(U i) const override { Check(i==0);return &stream; }
    void Bind() override { std::abort(); }
    void Unbind() override { std::abort(); }
};
struct Surface : gal::RenderTarget {
    U index;
    Surface(const gal::RenderTargetContext& c,U i):RenderTarget(c),index(i) {}
    ~Surface() override { Tombstone(index); }
    void Bind(U) override { std::abort(); }
    void* GetDC() const override { std::abort(); }
};
struct Device : ID3DDeviceResources,ShaderBindings {
    Format format;
    std::vector<uint32_t> stages{0};
    std::map<std::string,ShaderStates> renderStates{{"Present",{{1,2,3}}}};
    std::shared_ptr<gal::VertexFormat> LayoutFor(U type) {
        Check(type==16);
        return std::make_shared<Layout>();
    }
    struct Render {
        Device& host;
        auto GetVertexFormat(U type) { return host.LayoutFor(type); }
        std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext& c) {
            U id=data.Buffer(c.type,c.usage,c.count,c.stride,c.flag);
            Check(id<33);
            return std::make_shared<Buffer<gal::VertexBuffer>>(c,id?3:0);
        }
        std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext& c) {
            Check(data.Buffer(c.format,c.usage,c.count,0,c.flag)==33);
            return std::make_shared<Buffer<gal::IndexBuffer>>(c,1);
        }
        std::shared_ptr<gal::RenderTarget> CreateRenderTarget(const gal::RenderTargetContext& c) {
            return std::make_shared<Surface>(c,data.Allocate(c.width,c.height,c.format,c.asTexture));
        }
    } render{*this};

    const Device& Presets() const { return *this; }
    void ApplyRenderStates(const ShaderStates& states) {
        Check(states.size()==1 && states.front().state==1);
        State();
    }
    void SetProgram(int token) override { Apply(token); }
    int GetProgram(const std::string& path,const std::string& name,const ShaderDefines& defs,
                   const std::string& state,U flags,bool opt,bool global) override {
        std::printf("Program %s %s %s %u %u %u",path.c_str(),name.c_str(),state.c_str(),flags,opt,global);
        for (auto& d:defs) std::printf(" %s=%s",d.first.c_str(),d.second.c_str());
        std::puts("");
        return data.Token(name.c_str());
    }
    ShaderBinding GetBinding(int id,const std::string& name,const std::string& sampler) override {
        std::printf("Bind %u %s %s\n",unsigned(id),name.c_str(),sampler.c_str());
        return {&stages,nullptr};
    }
    ID3DVertexFormat* GetVertexFormat(U type) override {
        Check(type==3);
        return data.missing?nullptr:&format;
    }
    ID3DVertexSheet* CreateVertexSheet(U mode,U count,ID3DVertexFormat* layout) override {
        Check(!mode && count==4 && layout==&format);
        return new Sheet;
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        std::abort();
    }
    void Draw(const VertexRange& v,U topology) {
        Check(v.sheet!=nullptr);
        rangegpu::Draw(v.first,v.last,v.base,topology);
    }
};

struct Native {
    Device host;
    RangeRenderer range;
    void Range() {
        range.nextInstance=23;
        range.Initialize(host.render,host,host);
        for (const auto& stream:range.instances) Check(bool(stream));
        Check(range.format && range.indices && range.geometry && range.sourceMap.stages==&host.stages);
        std::printf("Range %u %u %u %d %d %d %d\n",range.vertexCount,range.indexCount,
                    range.nextInstance,range.featherOut,range.featherIn,range.blend,range.quad.program);
        Check(bool(range.quad.sheet)!=data.missing);
        if (range.quad.sheet) {
            range.quad.Draw(host);
            range.quad.Draw(host,host,"Absent");
            range.quad.Draw(host,host,"Present");
        }
        if (data.flags&64) {
            range.quad.Reset();
            Check(!range.quad.sheet);
        }
    }
    void Bloom() {
        draw::BloomRenderer post;
        Check(post.Initialize(host.render,host,host,data.width,data.height,data.head));
        std::printf("Post %u %u %u %u %u %d\n",post.halfWidth,post.halfHeight,
                    post.quarterWidth,post.quarterHeight,post.head,post.quad.program);
        Print(post.palette);
        for (U i=0;i<6;++i) {
            auto ref=post.Target(i);
            std::printf("%u %u ",static_cast<Surface*>(ref.get())->index,U(ref.use_count()));
        }
        std::puts("");
        for (U i=0;i<3;++i) {
            post.programs.names[i]="a long texture sheet reference";
            post.textures[i]=std::shared_ptr<ID3DTextureSheet>(
                reinterpret_cast<ID3DTextureSheet*>(this),[i](auto*) { Tombstone(i+6); });
        }
        auto refresh=[&] {
            post.OnChanged(nullptr);
            for (auto& t:post.textures) Check(!t);
            for (auto& name:post.programs.names) Check(name.empty());
        };
        if (data.flags&4) refresh();
        if (data.flags&16) {
            post.Reset();
            Check(!post.quad.sheet);
            for (auto& t:post.targets) Check(!t);
            if (data.flags&32) refresh();
        }
    }
};
} // namespace rangegpu
int main(int argc,char** argv) { return rangegpu::Run<rangegpu::Native>(argc,argv); }