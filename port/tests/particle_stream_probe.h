#pragma once
#include "particle_render_probe.h"
#include "particle_stream_fixture.h"
#include "../src/moho/ParticleStream.h"

namespace stream64 {
using namespace render64;
namespace st=streamtest;

template<class T> struct Buffer final : T {
    U kind;
    Buffer(const typename T::Context& c,U id) : T(c),kind(id) {}
    void* Lock(U first,U count,U flags) override { return st::Map(kind,first,count,flags); }
    void Unlock() override { st::Unmap(kind); }
};
struct InstanceLayout final : gal::VertexFormat {
    InstanceLayout() { type_=9; }
};
struct Backend : render64::Backend {
    std::shared_ptr<gal::VertexFormat> GetVertexFormat(U type) override {
        Require(type==9);
        Format(type);
        return std::make_shared<InstanceLayout>();
    }
    std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext& c) override {
        st::Buffer(3,c.count,2,c.usage);
        return std::make_shared<Buffer<gal::IndexBuffer>>(c,3);
    }
    std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext& c) override {
        auto id=c.type-1;
        st::Buffer(id,c.count,c.stride,c.usage);
        return std::make_shared<Buffer<gal::VertexBuffer>>(c,id);
    }
    bool SetLayout(std::shared_ptr<gal::VertexFormat> p) override {
        Require(p->Type()==9);
        return true;
    }
    void SetVertexBuffer(U stream,std::shared_ptr<gal::VertexBuffer> p,U freq,U first) override {
        Require(static_cast<Buffer<gal::VertexBuffer>&>(*p).kind==stream+1);
        st::Stream(stream,freq,first);
    }
    void SetIndexBuffer(std::shared_ptr<gal::IndexBuffer> p) override {
        Require(static_cast<Buffer<gal::IndexBuffer>&>(*p).kind==3);
    }
};
struct TrailStream final : ID3DVertexStream {
    std::shared_ptr<gal::VertexBuffer> GetBuffer() const override { return {}; }
    void* Lock(U first,U count,bool append,bool discard) override {
        return st::Map(4,first,count,st::Flags(append,discard));
    }
    void Unlock() override { st::Unmap(4); }
};
struct TrailVertices final : ID3DVertexSheet {
    mutable TrailStream stream;
    ~TrailVertices() override { st::TrailDeleted(4); }
    ID3DVertexStream* GetStream(U index) const override { Require(!index); return &stream; }
    U GetCount() const override { return 400; }
    void Bind() override { Geometry(4,true); }
    void Unbind() override { Geometry(4,false); }
};
struct TrailIndices final : ID3DIndexSheet {
    ~TrailIndices() override { st::TrailDeleted(5); }
    U GetCount() const override { return st::IndexCount; }
    void* Lock(U first,U count,bool append,bool discard) override {
        return st::Map(5,first,count,st::Flags(append,discard));
    }
    void Unlock() override { st::Unmap(5); }
    void Bind() override { Geometry(5,true); }
    void Unbind() override { Geometry(5,false); }
};
struct Pool : render64::Resources {
    ID3DVertexSheet* CreateVertexSheet(U usage,U count,ID3DVertexFormat* f) override {
        if (count!=400) return Resources::CreateVertexSheet(usage,count,f);
        Require(f==&layout);
        Created(usage,count);
        return new TrailVertices;
    }
    ID3DIndexSheet* CreateIndexSheet(U usage,U count) override {
        Require(!usage && count==st::IndexCount);
        return new TrailIndices;
    }
};
inline void Start() { render64::Start<Backend,Pool>(); }
inline void Stop() {
    TrailBuffer::ResetIndices();
    Require(!st::active);
    render64::Stop();
}
} // namespace stream64
