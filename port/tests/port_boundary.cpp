#include "boundary_fixture.h"
#include "../src/moho/BoundaryRenderer.h"
#include "gpg/VertexFormat.h"
#include <map>

namespace boundary {
using namespace Moho;
namespace gal=gpg::gal;
struct Layout : gal::VertexFormat { ~Layout() override { Drop(3); } };
struct Format : ID3DVertexFormat {
    U GetStreamCount() const override { return 1; }
    U GetStride(U) const override { return 32; }
    void Bind() override { std::abort(); }
};
template<class Base>
struct Buffer : Base {
    U id;
    ~Buffer() override { Drop(id); }
    Buffer(const typename Base::Context& c,U id):Base(c),id(id) {}
    void* Lock(U offset,U count,U flags) override { return data.Lock(id,offset,count,flags); }
    void Unlock() override { data.Unlock(id); }
};
struct QuadStream : ID3DVertexStream {
    std::shared_ptr<gal::VertexBuffer> GetBuffer() const override { std::abort(); }
    void* Lock(U first,U count,bool overwrite,bool discard) override {
        return data.Lock(3,first,count,2*overwrite+discard);
    }
    void Unlock() override { data.Unlock(3); }
};
struct Sheet : ID3DVertexSheet {
    mutable QuadStream stream;
    ~Sheet() override { Drop(4); }
    U GetCount() const override { return 4; }
    ID3DVertexStream* GetStream(U i) const override { Check(i==0);return &stream; }
    void Bind() override { std::abort(); }
    void Unbind() override { std::abort(); }
};
struct Device : ID3DDeviceResources,ShaderBindings {
    Format format;
    std::map<std::string,ShaderStates> renderStates;
    struct Render {
        std::shared_ptr<gal::VertexFormat> GetVertexFormat(U type) {
            Check(type==16);
            return std::make_shared<Layout>();
        }
        std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext& c) {
            U id=data.Create(c.type,c.usage,c.count,c.stride,c.flag);
            Check(id<2);
            return std::make_shared<Buffer<gal::VertexBuffer>>(c,id);
        }
        std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext& c) {
            Check(data.Create(c.format,c.usage,c.count,0,c.flag)==2);
            return std::make_shared<Buffer<gal::IndexBuffer>>(c,2);
        }
        auto GetPipelineState() { std::puts("Pipeline");return this; }
        void Clear(bool color,bool z,bool stencil,U argb,float depth,U mask) {
            Check(!color && !z && stencil && argb==~0u && depth==1 && !mask);
            std::puts("Clear");
        }
        void SetLayout(std::shared_ptr<gal::VertexFormat> p) {
            Check(bool(p));std::puts("Layout");
        }
        void SetVertexBuffer(U stream,std::shared_ptr<gal::VertexBuffer> v,U freq,U first) {
            Stream(stream,static_cast<Buffer<gal::VertexBuffer>*>(v.get())->id,freq,first);
        }
        void SetIndexBuffer(std::shared_ptr<gal::IndexBuffer> p) {
            Check(bool(p));std::puts("Indices");
        }
        void DrawIndexed(const gal::DrawIndexedContext& v) {
            Check(!v.minVertex && !v.baseVertex && !v.firstIndex);
            Indexed(v.topology,v.vertexCount,v.indexCount);
        }
    } render;
    const Device& Presets() const { return *this; }
    void ApplyRenderStates(const ShaderStates& states) { State(states.front().state); }
    void SetViewProjection(const gpg::Matrix4& matrix) override { Print(matrix); }
    void GlobalColor(const gpg::Vector4& color) { Print(color); }
    void SetProgram(int token) override { Select(token); }
    int GetProgram(const std::string& path,const std::string& name,const ShaderDefines& defs,
                   const std::string& state,U flags,bool opt,bool global) override {
        Check(defs.empty());
        return data.Compile(path.c_str(),name.c_str(),state.c_str(),flags,opt,global);
    }
    ID3DVertexFormat* GetVertexFormat(U type) override {
        Check(type==3);
        return &format;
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
        Submit(v.base,v.first,v.last,topology);
    }
};

struct Native {
    Device device;
    draw::BoundaryRenderer scene;
    Native() {
        if (data.flags&4) device.renderStates["RangeBackState"]={{0,1,2}};
        if (data.flags&8) device.renderStates["BoundaryFrameState"]={{1,2,3}};
    }
    void Initialize() {
        data.created=0;
        scene.Initialize(device.render,device,device);
        Check(data.created==3 && !scene.box.next && scene.quad.sheet);
    }
    gpg::Matrix4 Matrix() const {
        gpg::Matrix4 result;
        std::memcpy(&result,data.vp,sizeof result);
        return result;
    }
    void Boundary() {
        auto& v=data.area;
        scene.Draw(device.render,device,device,device,{v[0],v[1],v[2],v[3]},Matrix());
    }
    void Box() {
        gpg::AxisAlignedBox bounds;
        std::memcpy(&bounds,data.bounds,sizeof bounds);
        scene.box.Draw(device.render,device,bounds,Matrix());
    }
    void Probe() { Result(scene.box.next,scene.box.program,scene.quad.program,scene.box.back!=nullptr); }
    void Reset() {
        scene.Reset();
        auto& b=scene.box;
        Check(!b.format && !b.geometry && !b.indices && !b.instances && !scene.quad.sheet);
    }
};
} // namespace boundary
int main(int argc,char** argv) { return boundary::Run<boundary::Native>(argc,argv); }
