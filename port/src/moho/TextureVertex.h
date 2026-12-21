#pragma once
#include "gpg/Geometry.h"
#include <cstdint>
#include <cstring>
#include <cmath>

namespace Moho {

// 0x42ed10 also inlined twice by the font rasterizer. The original
// x87 integer store uses INT32_MIN for unordered or overflowing values.
inline int32_t CeilToInt(float value) {
    if (!(value >= -2147483648.f && value < 2147483648.f)) return INT32_MIN;
    return int32_t(std::ceil(value));
}

struct TextureUV {
    float u, v;
    TextureUV operator+(TextureUV b) const { return {u+b.u,v+b.v}; }              // 0x43fbb0
};
struct TextureVertex {
    gpg::Vector3 position;
    std::uint32_t color;
    TextureUV texCoord;

    TextureVertex() : color(~0u) {}                                            // 0x459ae0

    // 0x4292c0. The x87 float loads and stores quiet signaling NaNs.
    TextureVertex(gpg::Vector3 p, std::uint32_t packed, TextureUV uv)
        : position{Copy(p.x), Copy(p.y), Copy(p.z)}, color(packed), texCoord{Copy(uv.u), Copy(uv.v)} {}

private:
    static float Copy(float v) {
        std::uint32_t bits;
        std::memcpy(&bits, &v, sizeof bits);
        if ((bits & 0x7fffffffu) > 0x7f800000u) bits |= 0x00400000u;
        std::memcpy(&v, &bits, sizeof bits);
        return v;
    }
};
static_assert(sizeof(TextureVertex) == 24);

} // namespace Moho
