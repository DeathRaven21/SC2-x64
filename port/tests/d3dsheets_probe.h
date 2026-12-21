#pragma once
#include "cd3d_probe.h"
#include "../src/moho/D3DSheets.h"
#include "d3dsheets_fixture.h"

namespace sheets {
using namespace Moho;
namespace gal = gpg::gal;
using device_test::device;
static U live;
struct Format : gal::VertexFormat {
    explicit Format(U type) { type_=type; strides_.assign(strides,strides+numStreams); ++live; }
    ~Format() override { --live; }
};
template<class T> struct Buffer : T {
    U id;
    explicit Buffer(const typename T::Context& context) : T(context), id(nextId) { ++live; }
    ~Buffer() override { --live; }
    void* Lock(U first,U size,U flags) override { return Map(id,first,size,flags); }
    void Unlock() override { Trace('U',id); }
};
template<class T> static U Id(const std::shared_ptr<T>& p) {
    return p ? static_cast<Buffer<T>*>(p.get())->id : 0;
}
struct Backend : device_test::RendererProbe {
    std::shared_ptr<gal::VertexFormat> GetVertexFormat(U type) override {
        Trace('F',type);
        return std::make_shared<Format>(type);
    }
    std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext& c) override {
        if (!Allocate('I',c.format,c.count,2,c.usage,c.flag)) return {};
        return std::make_shared<Buffer<gal::IndexBuffer>>(c);
    }
    std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext& c) override {
        if (!Allocate('V',c.type,c.count,c.stride,c.usage,c.flag)) return {};
        return std::make_shared<Buffer<gal::VertexBuffer>>(c);
    }
    bool SetLayout(std::shared_ptr<gal::VertexFormat> p) override {
        Trace('f',p->Type());
        return true;
    }
    void SetVertexBuffer(U stream,std::shared_ptr<gal::VertexBuffer> p,U freq,U start) override {
        Trace('v',stream,Id(p),freq,start);
    }
    void SetIndexBuffer(std::shared_ptr<gal::IndexBuffer> p) override { Trace('i',Id(p)); }
};
static inline void Start() {
    gal::DeviceContext c(gal::DeviceContext::D3D9);
    gal::Device::Create<Backend,Backend>(c);
}
static void Stop() { gal::Device::Destroy(); }
} // namespace sheets
