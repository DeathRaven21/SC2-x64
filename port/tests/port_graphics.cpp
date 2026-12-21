#include "gpg/GraphicsContext.h"
#include "graphics_fixture.h"
using namespace gpg::gal;
static void Dump(const CubeRenderTargetContext& c) { Words({c.edge,c.format}); }
static void Dump(const DrawContext& c) { Words({c.topology,c.vertexCount,c.firstVertex,c.Primitives()}); }
static void Dump(const DrawIndexedContext& c) {
    Words({c.topology,c.minVertex,c.vertexCount,c.indexCount,c.firstIndex,unsigned(c.baseVertex),c.Primitives()});
}
static void Dump(const DepthStencilTargetContext& c) {
    Words({c.width,c.height,c.format,c.asTexture,c.sampleType,c.sampleQuality,c.option1c,c.option20});
}
static void Dump(const IndexBufferContext& c) { Words({c.format,c.count,c.usage,c.flag}); }
static void Dump(const VertexBufferContext& c) { Words({c.type,c.usage,c.count,c.stride,c.flag}); }
static void Dump(const RenderTargetContext& c) {
    Words({c.width,c.height,c.format,c.asTexture,c.sampleType,c.sampleQuality,c.option1c});
}
static void Dump(const TextureContext& c) {
    Words({c.source,c.type,c.usage,c.format,c.levels,c.skipLevels,c.width,c.height,c.option50});
    StringData(c.name.c_str(),c.bytes.mBegin,c.bytes.mEnd,c.bytes.mData.use_count());
}
static void Defaults() {
    Dump(CubeRenderTargetContext());
    Dump(DrawContext());
    Dump(DrawIndexedContext());
    Dump(DepthStencilTargetContext());
    Dump(IndexBufferContext());
    Dump(VertexBufferContext());
    Dump(RenderTargetContext());
    Dump(TextureContext());
    CursorContext c;
    Words({unsigned(c.hotspot.x),unsigned(c.hotspot.y),bool(c.texture)});
}
static void Draws(const Parameters& p) {
    Dump(DrawContext(p.topology,p.count,p.x));
    Dump(DrawIndexedContext(p.topology,p.y,p.count,p.x,p.base));
    Dump(DrawIndexedContext(p.topology,p.z,p.y,p.count,p.x,p.base));
    Dump(IndexBufferContext(p.count));
    Dump(VertexBufferContext(p.topology,p.count,p.x,p.y));
}
static void Targets(const Parameters& p) {
    Dump(CubeRenderTargetContext(p.x,p.format));
    Dump(DepthStencilTargetContext(p.x,p.y,p.format));
    Dump(DepthStencilTargetContext(p.x,p.y));
    Dump(RenderTargetContext(p.x,p.y,p.format));
    RenderTargetContext rt(p.x,p.y,p.format,p.z);
    Dump(rt);
    TextureContext fromTarget(rt);
    Dump(fromTarget);
    fromTarget.format = p.format;
    Dump(fromTarget.AsRenderTarget());
}
static void Shared(const Parameters& p, const char* name, const char* bytes, unsigned length, int change) {
    Dump(TextureContext(name));
    gpg::MemBuffer<const char> data(gpg::CopyMemBuffer(bytes,length));
    if (length) { ++data.mBegin; --data.mEnd; }
    auto src = data.mData.get();
    {
        CursorContext c({int(p.x),int(p.y)},std::shared_ptr<Texture>(data.mData,
                        reinterpret_cast<Texture*>(const_cast<char*>(src))));
        Words({unsigned(c.hotspot.x),unsigned(c.hotspot.y),bool(c.texture),unsigned(c.texture.use_count())});
    }
    {
        TextureContext t(name,data,p.format,p.x,p.y);
        Dump(t);
        t.type = p.x; t.skipLevels = p.y; t.levels = p.count; t.option50 = p.z;
        TextureContext copy(t);
        if (copy.bytes.mData.get() != src) std::abort();
        Dump(copy);
        unsigned* fields[]{&copy.source,&copy.type,&copy.usage,&copy.format,&copy.levels,
                           &copy.skipLevels,&copy.width,&copy.height,&copy.option50};
        if (change < 9) *fields[change] ^= 1;
        if (change == 9) copy.name += "!";
        if (change == 10) copy.bytes = {};
        Words({t.SameLayout(copy),copy.SameLayout(t)});
    }
    Words({unsigned(data.mData.use_count())});
}
#include "graphics_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 6000); }
