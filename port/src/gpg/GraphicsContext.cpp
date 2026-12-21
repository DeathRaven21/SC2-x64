#include "gpg/GraphicsContext.h"

namespace gpg::gal {

// 0xb97b30. The strip cases use unsigned subtraction even for incomplete strips.
uint32_t PrimitiveCount(uint32_t topology, uint32_t elements) {
    switch (topology) {
    case 1: return elements;
    case 2: return elements >> 1;
    case 3: return elements - 1;
    case 4: return elements / 3;
    case 5: return elements - 2;
    case 6: return elements >> 2;
    default: return 0;
    }
}

// 0xb99b70. Only the dimensions and mapped format survive conversion.
TextureContext::TextureContext(const RenderTargetContext& rt) : width(rt.width), height(rt.height) {
    switch (rt.format) {
    case 0: format = 0; break;
    case 2: format = 2; break;
    case 3: format = 3; break;
    case 6: format = 4; break;
    case 7: format = 14; break;
    default: format = 20; break;
    }
}

// 0xb99ef0 uses a different fallback value from the other direction.
RenderTargetContext TextureContext::AsRenderTarget() const {
    uint32_t target;
    switch (format) {
    case 0: target = 0; break;
    case 2: target = 2; break;
    case 3: target = 3; break;
    case 4: target = 6; break;
    case 14: target = 7; break;
    default: target = 11; break;
    }
    return RenderTargetContext(width, height, target);
}

// 0xb99f80 excludes both the filename and the shared source data.
bool TextureContext::SameLayout(const TextureContext& b) const {
    return source == b.source && type == b.type && usage == b.usage && format == b.format &&
           width == b.width && height == b.height && levels == b.levels &&
           skipLevels == b.skipLevels && option50 == b.option50;
}

} // namespace gpg::gal
