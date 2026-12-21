#pragma once
#include "Display.h"
#include "GraphicsContext.h"
#include <memory>
#include <utility>

namespace gpg::gal {
class Renderer;
struct DeviceCalls9;
struct DeviceCalls10;
class CubeRenderTarget;
class RenderTarget;
class DepthStencilTarget;
class VertexFormat;
class VertexBuffer;
class IndexBuffer;
class Query;
class Effect;
struct EffectContext;

struct QueryContext {
    uint32_t type = 0, option = 0; // 0xb99a60
};

struct OutputContext {
    using Color = std::shared_ptr<RenderTarget>;
    using Depth = std::shared_ptr<DepthStencilTarget>;
    using Cube = std::shared_ptr<CubeRenderTarget>;
    Cube cube;
    uint32_t face = 0;
    Color colors[2];
    Depth depth;
    uint32_t option28 = ~0u, option2c = ~0u, option30 = 0;

    OutputContext() = default;                                            // 0xb99510
    OutputContext(Color c, Depth d, uint32_t a, uint32_t b)                // 0xb99580
        : colors{std::move(c),{}}, depth(std::move(d)), option28(a), option2c(b) {}
    OutputContext(Cube c, uint32_t side, Depth d, uint32_t a, uint32_t b)  // 0xb996c0
        : cube(std::move(c)), face(side), depth(std::move(d)), option28(a), option2c(b) {}
    OutputContext(Color c, Color c2, Depth d, uint32_t a, uint32_t b)      // 0xb997e0
        : colors{std::move(c),std::move(c2)}, depth(std::move(d)), option28(a), option2c(b) {}
    OutputContext(const OutputContext&) = default;                         // 0x432d80
    OutputContext& operator=(const OutputContext&) = default;              // 0xb95f90
    virtual ~OutputContext() = default;                                    // 0xb999a0
};

// The active renderer owns the output selection. The vtable calls below use
// typed native objects and shared_ptr return values instead of x86 stack slots.
class Device {
    static std::unique_ptr<Device> owner_;
    static Device* active_;                     // 0x18f3238

    template<class Backend,class... Args>
    static Device* Install(const DeviceContext& context, Args&&... args) {
        auto p = std::make_unique<Backend>(std::forward<Args>(args)...);
        auto* renderer = p.get();
        owner_ = std::move(p);
        active_ = renderer;
        renderer->Initialize(context);
        return active_;
    }
protected:
    Device() = default;                          // 0xb9b3f0
    OutputContext output_;
public:
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    virtual ~Device() = default;                 // 0xb9b3e0

    // 0xb95e10 destroys the old device before testing the requested API.
    // Publish the new instance before its backend starts initializing.
    static Renderer* Create(const DeviceContext&);
    static Renderer* Create(const DeviceContext&, const DeviceCalls9&, const DeviceCalls10&);
    template<class Renderer9, class Renderer10>
    static Device* Create(const DeviceContext& context) {
        Destroy();
        switch (context.api) {
        case DeviceContext::D3D9: return Install<Renderer9>(context);
        case DeviceContext::D3D10: return Install<Renderer10>(context);
        default: return nullptr;
        }
    }
    static void Destroy();                        // 0xb95f30
    static bool IsReady();                        // 0xb95f50
    static Device* GetInstance();                 // 0xb95f60
    virtual const DeviceContext& GetContext() const = 0;
    virtual void SetOutput(const OutputContext& c) { output_ = c; } // 0xb95f70
    void GetOutput(OutputContext& c) const { c = output_; }         // 0xb96100

    virtual std::shared_ptr<Texture> CreateTexture(const TextureContext&) = 0;
    virtual std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&) = 0;
    virtual std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&) = 0;
    virtual std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&) = 0;
    virtual std::shared_ptr<VertexFormat> GetVertexFormat(unsigned) = 0;
    virtual std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext&) = 0;
    virtual std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext&) = 0;
    virtual std::shared_ptr<Query> CreateQuery(const QueryContext&) = 0;
    virtual std::shared_ptr<Effect> CreateEffect(const EffectContext&) = 0;
};

std::shared_ptr<Effect> CreateEffect(const EffectContext&);
std::shared_ptr<Texture> CreateTexture(const TextureContext&);
std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext&);
std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext&);
std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext&);
std::shared_ptr<VertexFormat> GetVertexFormat(unsigned);
std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext&);
std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext&);
std::shared_ptr<Query> CreateQuery(const QueryContext&);

} // namespace gpg::gal
