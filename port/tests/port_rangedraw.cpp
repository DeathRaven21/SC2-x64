#include "rangedraw_fixture.h"
#include "../src/moho/RangeGraphics.h"
#include "gpg/VertexFormat.h"

namespace rangedraw {
using namespace Moho;
namespace gal=gpg::gal;

struct Layout : gal::VertexFormat {};
struct Index : gal::IndexBuffer {
    Index():IndexBuffer(gal::IndexBufferContext(333)) {}
    void* Lock(U,U,U) override { std::abort(); }
    void Unlock() override { std::abort(); }
};
struct Vertex : gal::VertexBuffer {
    U id;
    explicit Vertex(U i):VertexBuffer({3,100,16,2}),id(i) {}
    void* Lock(U offset,U size,U flags) override { return current->Lock(id,offset,size,flags); }
    void Unlock() override { current->Unlock(id); }
};
struct Depth : gal::DepthStencilTarget {
    void Bind(U) override { std::abort(); }
};
struct Surface : gal::RenderTarget {
    U id;
    explicit Surface(U i):id(i) {}
    void* GetDC() const override { std::abort(); }
    void Bind(U stage) override { Event("bind",id,stage); }
};
struct Sheet : ID3DVertexSheet {
    U GetCount() const override { return 4; }
    void Bind() override { std::abort(); }
    void Unbind() override { std::abort(); }
};

struct Native : ShaderBindings {
    RangeRenderer r;
    ShaderStates states;
    auto GetPipelineState() { return this; }
    void ClearTextures() { Event("textures"); }
    auto DefaultDepth() { return this; }
    std::shared_ptr<Depth> GetDepth() { Event("depth");return std::make_shared<Depth>(); }
    void SetOutput(const gal::OutputContext& target) {
        Check(target.depth && !target.colors[1] && target.option28==~0u && target.option2c==~0u);
        Event("target",static_cast<Surface*>(target.colors[0].get())->id);
    }
    void Clear(bool color,bool depth,bool stencil,U argb,float z,U mask) {
        Check(color && !depth && !stencil && !argb && z==1 && !mask);
        Event("clear");
    }
    void GlobalColor(const gpg::Vector4& v) { Print(v); }
    void SetLayout(std::shared_ptr<gal::VertexFormat> value) {
        Check(value==r.format);Event("layout");
    }
    void SetIndexBuffer(std::shared_ptr<gal::IndexBuffer> value) {
        Check(value==r.indices);Event("indices");
    }
    void SetProgram(int id) override { Event("program",id); }
    void SetVertexBuffer(U stream,std::shared_ptr<gal::VertexBuffer> value,U frequency,U start) {
        Event("stream",stream,static_cast<Vertex*>(value.get())->id,frequency,start);
    }
    void DrawIndexed(const gal::DrawIndexedContext& args) {
        Check(!args.minVertex && !args.baseVertex && !args.firstIndex);
        Event("indexed",args.topology,args.vertexCount,args.indexCount);
    }
    void SetSampler(uint32_t stage,const ShaderStates* sampler) override {
        Check(sampler==&states);Event("sampler",stage);
    }
    void Draw(const VertexRange& v,U prim) {
        Check(v.sheet==r.quad.sheet.get());
        Event("quad",v.base,v.first,v.last,prim);
    }
    Native() {
        r.quad.sheet.reset(new Sheet);
        r.format=std::make_shared<Layout>();
        r.geometry=std::make_shared<Vertex>(32);
        r.indices=std::make_shared<Index>();
        for (U i=0;i<32;++i) r.instances[i]=std::make_shared<Vertex>(i);
        for (U i=0;i<2;++i) r.targets[i]=std::make_shared<Surface>(i);
    }
    void Draw(Trial& t) {
        r.vertexCount=t.vertices; r.indexCount=t.indices;
        r.pass=t.pass; r.nextInstance=t.stream;
        r.featherOut=t.featherOut; r.featherIn=t.featherIn; r.blend=t.blend;
        r.sourceMap={&t.stages,&states};
        RangeRings rings;
        for (const auto& c:t.rings) rings.Add({c.x,c.z,c.low,c.high});
        auto& v=t.color;
        RangeGraphics<Native,Native,Native> graphics{r,*this,*this,*this,*this};
        graphics.Draw({v.x,v.y,v.z,v.w},rings,t.cutout);
        t.Finish(r.pass,r.nextInstance);
    }
};
} // namespace rangedraw
int main(int argc,char** argv) { return rangedraw::Run<rangedraw::Native>(argc,argv); }