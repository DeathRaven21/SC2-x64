#pragma once
#include "BatchTexture.h"
#include "TextureVertex.h"

namespace Moho {

struct IGlyphRenderer {
    virtual ~IGlyphRenderer() = default;
    virtual void SetTexture(const std::shared_ptr<CD3DBatchTexture>& texture) = 0; // 0x43a9d0
    virtual void DrawQuad(const TextureVertex& a, const TextureVertex& b,
                          const TextureVertex& c, const TextureVertex& d) = 0;    // 0x43aff0
};

} // namespace Moho
