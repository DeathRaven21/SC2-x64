#include "gpg/GraphicsDevice.h"

namespace gpg::gal {

std::unique_ptr<Device> Device::owner_;
Device* Device::active_ = nullptr;
// 0xb95f30. GetInstance continues to identify the device during teardown.
void Device::Destroy() {
    owner_.reset();
    active_ = nullptr;
}
bool Device::IsReady() { return bool(active_); }                   // 0xb95f50
Device* Device::GetInstance() { return active_; }             // 0xb95f60

// Each factory requires an active device. Preserve the exact virtual
// operation and the returned resource, including a null pointer on failure.
std::shared_ptr<Effect> CreateEffect(const EffectContext& c) { // 0xb98160, +0x24
    return Device::GetInstance()->CreateEffect(c);
}
std::shared_ptr<Texture> CreateTexture(const TextureContext& c) { // 0xb99fe0, +0x28
    return Device::GetInstance()->CreateTexture(c);
}
std::shared_ptr<RenderTarget> CreateRenderTarget(const RenderTargetContext& c) { // 0xb99cd0, +0x2c
    return Device::GetInstance()->CreateRenderTarget(c);
}
std::shared_ptr<CubeRenderTarget> CreateCubeRenderTarget(const CubeRenderTargetContext& c) { // 0xb95870, +0x30
    return Device::GetInstance()->CreateCubeRenderTarget(c);
}
std::shared_ptr<DepthStencilTarget> CreateDepthStencilTarget(const DepthStencilTargetContext& c) { // 0xb95a80, +0x34
    return Device::GetInstance()->CreateDepthStencilTarget(c);
}
std::shared_ptr<VertexFormat> GetVertexFormat(unsigned i) { // 0xb9a0a0, +0x38
    return Device::GetInstance()->GetVertexFormat(i);
}
std::shared_ptr<VertexBuffer> CreateVertexBuffer(const VertexBufferContext& c) { // 0xb9a080, +0x3c
    return Device::GetInstance()->CreateVertexBuffer(c);
}
std::shared_ptr<IndexBuffer> CreateIndexBuffer(const IndexBufferContext& c) { // 0xb992d0, +0x40
    return Device::GetInstance()->CreateIndexBuffer(c);
}
std::shared_ptr<Query> CreateQuery(const QueryContext& c) { // 0xb99a80, +0x44
    return Device::GetInstance()->CreateQuery(c);
}

} // namespace gpg::gal
