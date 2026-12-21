#include "d3dsheets_probe.h"
#include "../src/moho/ParticleBuffer.h"
#include "particlebuf_fixture.h"

namespace particles {
namespace gal=gpg::gal;
template<class T> struct Buffer final : sheets::Buffer<T> {
    explicit Buffer(const typename T::Context& c) : sheets::Buffer<T>(c) {}
    void* Lock(U first,U bytes,U flags) override { return Map(this->id,first,bytes,flags); }
    void Unlock() override { Unmap(this->id); }
};
struct Backend final : sheets::Backend {
    std::shared_ptr<gal::IndexBuffer> CreateIndexBuffer(const gal::IndexBufferContext& c) override {
        if (!sheets::Allocate('I',c.format,c.count,2,c.usage,c.flag)) return {};
        return std::make_shared<Buffer<gal::IndexBuffer>>(c);
    }
    std::shared_ptr<gal::VertexBuffer> CreateVertexBuffer(const gal::VertexBufferContext& c) override {
        if (!sheets::Allocate('V',c.type,c.count,c.stride,c.usage,c.flag)) return {};
        return std::make_shared<Buffer<gal::VertexBuffer>>(c);
    }
};
void Test(const Case& c) {
    auto a=std::make_shared<U>(c.capacity),b=std::make_shared<U>(c.n);
    auto first=a,second=b;
    first.swap(second);
    first.swap(first);
    Check(first.get()==b.get() && second.get()==a.get());
    U* x=a.get();
    U* y=b.get();
    std::swap(x,y);
    Trace('S',*first,*second,*x,*y);
    {
        Moho::ParticleBuffer buffer(c.capacity);
        Trace('C',buffer.Capacity());
        auto draw=[&]() { buffer.Draw(c.first,c.count); };
        switch (c.action) {
        case 0: draw(); break;
        case 1: buffer.Unlock(); break;
        case 2: Trace('G',buffer.Create()); break;
        default: break;
        }
        Trace('A',buffer.Lock(c.n)!=nullptr);
        buffer.Unlock();
        Trace('B',buffer.Lock(c.offset,c.n)!=nullptr);
        buffer.Unlock();
        draw();
        if (c.action&1) {
            buffer.Reset();
            Check(!sheets::live);
            draw();
        }
    }
    Check(!sheets::live);
}
} // namespace particles
int main(int argc,char** argv) {
    namespace gal=gpg::gal;
    if (Moho::ParticleBuffer(1).Create()) std::abort();
    gal::Device::Create<particles::Backend,particles::Backend>(gal::DeviceContext(gal::DeviceContext::D3D9));
    int result=particles::Run(argc,argv);
    sheets::Stop();
    return result;
}
