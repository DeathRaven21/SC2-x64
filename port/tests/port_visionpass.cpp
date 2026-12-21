#include "visionpass_fixture.h"
#include "../src/moho/VisionGeometry.h"

namespace visionpass {
using namespace gpg::gal;
using Moho::VisionDB;

struct Layout final : VertexFormat {
    explicit Layout(U type) { type_=type; Create(Format,type,0,0,0); }
    ~Layout() override { Release(Format); }
};
template<class Buffer>
struct Memory final : Buffer {
    unsigned id;
    Memory(unsigned kind,const typename Buffer::Context& context) : Buffer(context),id(kind) {}
    ~Memory() override { Release(id); }
    void* Lock(U p,U n,U f) override { return visionpass::Lock(id,p,n,f); }
    void Unlock() override { visionpass::Unlock(id); }
};
struct DeviceProbe : Moho::ShaderBindings {
    std::shared_ptr<VertexFormat> GetVertexFormat(U type) { return std::make_shared<Layout>(type); }
    std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) {
        U id=c.type==2 ? U(Disk) : Slot+slot++;
        Create(id,c.type,c.usage,c.count,c.stride);
        return std::make_shared<Memory<VertexBuffer>>(id,c);
    }
    std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) {
        Create(Index,c.format,c.usage,c.count,0);
        return std::make_shared<Memory<IndexBuffer>>(Index,c);
    }
    int GetProgram(const std::string& path,const std::string& name,const Moho::ShaderDefines& d,
                   const std::string& state,U format,bool a,bool b) override {
        Check(d.empty());
        return Program(path.c_str(),name.c_str(),state.c_str(),format,a,b);
    }
    DeviceProbe* GetPipelineState() { return this; }
    void ClearTextures() { Record({105}); }
    void SetOutput(const OutputContext& c) {
        Check(!c.depth && !c.colors[0]); Record({106,c.option28,c.option2c});
    }
    void Clear(bool c,bool d,bool s,U argb,float depth,U stencil) {
        Record({107,c,d,s,argb,floats::Bits(depth),stencil});
    }
    void SetLayout(const std::shared_ptr<VertexFormat>& f) { Record({108,f->Type()}); }
    void SetIndexBuffer(const std::shared_ptr<IndexBuffer>& b) {
        Record({109,static_cast<Memory<IndexBuffer>&>(*b).id});
    }
    void SetVertexBuffer(U stream,const std::shared_ptr<VertexBuffer>& b,U frequency,U start) {
        Record({110,stream,static_cast<Memory<VertexBuffer>&>(*b).id,frequency,start});
    }
    void SetProgram(int id) override { Record({111,U(id)}); }
    void DrawIndexed(const DrawIndexedContext& c) {
        visionpass::Draw(c.topology,c.minVertex,c.vertexCount,c.indexCount,c.firstIndex,U(c.baseVertex));
    }
};

struct Native {
    using Point=VisionDB::Point;
    VisionDB db;
    std::array<std::unique_ptr<VisionDB::Handle>,520> handles{};
    DeviceProbe device;
    Moho::draw::VisionGeometry geometry;
    Native(float w,float h,U i) : db(w,h) {
        gpg::fastvector_n<VisionDB::Circle,250> v;
        VisionDB::Circle records[251]{};
        v.InsertRange(v.begin(),records,records+(i&1 ? 251 : 249));
        Record({U(v.size()),U(v.begin()==v.mInline)});
        v.ResetStorage();
        Record({U(v.size()),U(v.begin()==v.mInline),U(v.capacity())});
    }
    void Add(U i,Point a,Point b,float radius,bool allied) {
        handles[i]=db.Create(a,b);
        handles[i]->Update(a,b,radius,allied);
    }
    void Initialize() { Check(geometry.Initialize(device,device)); }
    void Reset() { geometry.Reset(); }
    void Draw(float t,float shrink,float feather) {
        geometry.Draw(device,device,db,t,shrink,feather,{});
    }
};
} // namespace visionpass
int main(int argc,char** argv) { visionpass::Run<visionpass::Native>(argc,argv); }
