#pragma once
#include "MemBuffer.h"
#include <cstdint>
#include <string>

namespace gpg::gal {

struct CubeRenderTargetContext {
    uint32_t edge = 0, format = 0;
    CubeRenderTargetContext() = default;                                                // 0xb95810
    CubeRenderTargetContext(uint32_t s, uint32_t f) : edge(s), format(f) {}              // 0xb95840
    virtual ~CubeRenderTargetContext() = default;                                       // 0xb95860
};

class Texture;
struct CursorContext {
    struct Point { int32_t x, y; };
    Point hotspot{};
    std::shared_ptr<Texture> texture;
    CursorContext() = default;                                                          // 0xb95890
    CursorContext(Point p, std::shared_ptr<Texture> t) : hotspot(p), texture(std::move(t)) {} // 0xb95910
    virtual ~CursorContext() = default;                                                 // 0xb95980
};

struct DepthStencilTargetContext {
    uint32_t width = 0, height = 0, format = 0;
    bool asTexture = false;
    uint32_t sampleType = 0, sampleQuality = 0, option1c = 1, option20 = 0;
    DepthStencilTargetContext() = default;                                             // 0xb959c0
    DepthStencilTargetContext(uint32_t w, uint32_t h, uint32_t f = 3)                    // 0xb95a10, 0xb95a40
        : width(w), height(h), format(f) {}
    virtual ~DepthStencilTargetContext() = default;                                     // 0xb95a70
};

uint32_t PrimitiveCount(uint32_t topology, uint32_t elements);                           // 0xb97b30
struct DrawContext {
    uint32_t topology = 0, vertexCount = 0, firstVertex = 0;
    DrawContext() = default;                                                           // 0xb97b80
    DrawContext(uint32_t t, uint32_t n, uint32_t first)                                 // 0xb97bc0
        : topology(t), vertexCount(n), firstVertex(first) {}
    virtual ~DrawContext() = default;                                                  // 0xb97be0
    uint32_t Primitives() const { return PrimitiveCount(topology, vertexCount); }        // 0xb97bf0
};
struct DrawIndexedContext {
    uint32_t topology = 0, minVertex = 0, vertexCount = 0, indexCount = 0, firstIndex = 0;
    int32_t baseVertex = 0;
    DrawIndexedContext() = default;                                                    // 0xb97c00
    DrawIndexedContext(uint32_t t, uint32_t nv, uint32_t ni, uint32_t first, int32_t base) // 0xb97c40
        : DrawIndexedContext(t,0,nv,ni,first,base) {}
    DrawIndexedContext(uint32_t t, uint32_t min, uint32_t nv, uint32_t ni, uint32_t first, int32_t base) // 0xb97c70
        : topology(t), minVertex(min), vertexCount(nv), indexCount(ni), firstIndex(first), baseVertex(base) {}
    virtual ~DrawIndexedContext() = default;                                           // 0xb97ca0
    uint32_t Primitives() const { return PrimitiveCount(topology, indexCount); }         // 0xb97cb0
};

struct IndexBufferContext {
    uint32_t format = 0, count = 0, usage = 0;
    bool flag = false;
    IndexBufferContext() = default;                                                    // 0xb99260
    explicit IndexBufferContext(uint32_t n) : format(1), count(n), usage(1) {}          // 0xb992a0
    virtual ~IndexBufferContext() = default;                                           // 0xb992c0
};
struct VertexBufferContext {
    uint32_t type = 0, usage = 0, count = 0, stride = 0;
    bool flag = false;
    VertexBufferContext() = default;                                                   // 0xb9a000
    VertexBufferContext(uint32_t t, uint32_t n, uint32_t s, uint32_t u)                 // 0xb9a040
        : type(t), usage(u), count(n), stride(s) {}
    virtual ~VertexBufferContext() = default;                                          // 0xb9a070
};

struct RenderTargetContext {
    uint32_t width = 0, height = 0, format = 0;
    bool asTexture = true;
    uint32_t sampleType = 0, sampleQuality = 0, option1c = 0;
    RenderTargetContext() = default;                                                   // 0xb99ae0
    RenderTargetContext(uint32_t w, uint32_t h, uint32_t f)                             // 0xb99b00
        : width(w), height(h), format(f) {}
    RenderTargetContext(uint32_t w, uint32_t h, uint32_t f, uint32_t option)            // 0xb99b30
        : width(w), height(h), format(f), asTexture(false), option1c(option) {}
    virtual ~RenderTargetContext() = default;                                          // 0xb99b60
};

struct TextureContext {
    uint32_t source = 0;
    std::string name;
    MemBuffer<const char> bytes;
    uint32_t type = 0, usage = 0, format = 0, levels = 0, skipLevels = 0;
    uint32_t width = 0, height = 0, option50 = 0;
    TextureContext() = default;                                                        // 0xb99cf0
    TextureContext(const TextureContext&) = default;                                    // 0xb99c20
    TextureContext& operator=(const TextureContext&) = default;
    explicit TextureContext(const char* file) : source(1), name(file), usage(1) {}      // 0xb99d30
    TextureContext(const char* file, const MemBuffer<const char>& data, uint32_t fmt,   // 0xb99db0
                   uint32_t w, uint32_t h)
        : source(1), name(file), bytes(data), usage(1), format(fmt), width(w), height(h) {}
    virtual ~TextureContext() = default;                                                // 0xb99e50
    explicit TextureContext(const RenderTargetContext&);                               // 0xb99b70
    RenderTargetContext AsRenderTarget() const;                                        // 0xb99ef0
    bool SameLayout(const TextureContext&) const;                                      // 0xb99f80
};

} // namespace gpg::gal
