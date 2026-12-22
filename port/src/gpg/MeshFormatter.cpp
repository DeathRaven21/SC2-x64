#include "gpg/MeshFormatter.h"
#include "gpg/GraphicsDevice.h"
#include "gpg/Float16.h"
#include "FloatMath.h"
#include <cstring>

namespace gpg::gal {

bool MeshFormatter::hardwareInstancing = true;
bool MeshFormatter::allowFloat16 = true;

bool MeshFormatter::CanFloat16() {
    const auto& context = Device::GetInstance()->GetContext();
    return allowFloat16 && context.supportsFloat16;
}

// 0xb99440. Query the current device even when the command line disables it.
bool MeshFormatter::CanInstance9() {
    const auto& context = Device::GetInstance()->GetContext();
    return hardwareInstancing && context.supportsInstancing;
}

// 0xb99470. The D3D10 list falls through to the two D3D9 candidates.
const MeshFormatter* MeshFormatter::Select(int influences) {
    static const HardwareVertexFormatterFW_D3D9 fixed;    // 0xba90c0, 0x152b6b0
    static const HardwareVertexFormatterVW_D3D9 weighted; // 0xba92a0, 0x152b6b4
    static const HardwareVertexFormatterD3D10 d3d10;       // 0xbb7510, 0x152b6b8
    switch (Device::GetInstance()->GetContext().api) {
    case DeviceContext::D3D10:
        if (d3d10.Supports(influences)) return &d3d10;
        [[fallthrough]];
    case DeviceContext::D3D9:
        if (fixed.Supports(influences)) return &fixed;
        if (weighted.Supports(influences)) return &weighted;
        break;
    default:
        break;
    }
    return nullptr;
}

bool HardwareVertexFormatterFW_D3D9::Supports(int n) const { return CanInstance9() && n <= 1; } // 0xba9100
bool HardwareVertexFormatterVW_D3D9::Supports(int n) const { return CanInstance9() && n <= 4; } // 0xba92e0
bool HardwareVertexFormatterD3D10::Supports(int) const { // 0xbb7550
    return Device::GetInstance()->GetContext().supportsInstancing;
}

std::shared_ptr<VertexFormat> HardwareVertexFormatterFW_D3D9::Format() const { return GetVertexFormat(12); } // 0xba9130
std::shared_ptr<VertexFormat> HardwareVertexFormatterFW_D3D9::FormatWithStream2() const { return GetVertexFormat(13); } // 0xba9160
std::shared_ptr<VertexFormat> HardwareVertexFormatterVW_D3D9::Format() const { return GetVertexFormat(14); } // 0xba9310
std::shared_ptr<VertexFormat> HardwareVertexFormatterVW_D3D9::FormatWithStream2() const { return GetVertexFormat(15); } // 0xba9340
std::shared_ptr<VertexFormat> HardwareVertexFormatterD3D10::Format() const { return GetVertexFormat(14); } // 0xbb7570
std::shared_ptr<VertexFormat> HardwareVertexFormatterD3D10::FormatWithStream2() const { return GetVertexFormat(15); } // 0xbb75a0

unsigned HardwareVertexFormatterFW_D3D9::Stride(int stream) const { return stream ? 44 : 36; } // 0xba9190
unsigned HardwareVertexFormatterVW_D3D9::Stride(int) const { return 44; } // 0xba9370
unsigned HardwareVertexFormatterD3D10::Stride(int stream) const { return stream ? 44 : 64; } // 0xbb75d0

namespace {
template<class T>
void Store(uint8_t* out, const T& value) {
    std::memcpy(out, &value, sizeof value);
}

void Half(uint8_t* out, float value) {
    Store(out, FloatToHalf(value));
}

void Half2(uint8_t* out, const float* uv) { // 0xba8ff0
    Half(out, uv[0]);
    Half(out+2, uv[1]);
}

void Half3(uint8_t* out, const Vector3& p) { // 0xba9040
    Half(out, p.x);
    Half(out+2, p.y);
    Half(out+4, p.z);
}

} // namespace

// 0xa12bd0. CVTTSS2SI truncates toward zero. Invalid conversions yield
// 0x80000000, whose low half is zero. Values beyond [-1,1] wrap.
void Short4N(uint8_t* out, const Vector3& v) {
    uint16_t packed[4]{};
    for (int i = 0; i < 3; ++i) {
        const float f = v[i] * 32767.f;
        if (f >= -2147483648.f && f < 2147483648.f)
            packed[i] = uint16_t(int32_t(f));
    }
    Store(out, packed);
}

namespace {
void Basis9(uint8_t* out, const MeshVertex& v) {
    Short4N(out, v.normal);
    Short4N(out+8, v.tangent);
    Short4N(out+16, v.binormal);
}

void PackInstance(uint8_t* out, const MeshVertex& v) {
    Store(out, v.instanceBytes);
    for (int i = 0; i < 10; ++i) Store(out+4+i*4, LoadX87(v.instanceData[i]));
}

void Float3(uint8_t* out, const Vector3& v) {
    for (int i = 0; i < 3; ++i) Store(out+i*4, LoadX87(v[i]));
}
} // namespace

// 0xba91b0
void HardwareVertexFormatterFW_D3D9::Pack(int stream, void* dest, const MeshVertex& v) const {
    auto* out = static_cast<uint8_t*>(dest);
    if (stream) return PackInstance(out, v);
    Half3(out, v.position);
    Half(out+6, float(v.blendIndices[0]));
    Basis9(out+12, v);
    Half2(out+8, v.uv);
}

// 0xba9380
void HardwareVertexFormatterVW_D3D9::Pack(int stream, void* dest, const MeshVertex& v) const {
    auto* out = static_cast<uint8_t*>(dest);
    if (stream) return PackInstance(out, v);
    Half3(out, v.position);
    // Bytes 6 and 7 of the FLOAT16_4 element retain the destination's contents.
    Store(out+8, v.blendIndices);
    Store(out+12, v.blendWeights);
    Basis9(out+20, v);
    Half2(out+16, v.uv);
}

// 0xbb75f0. Position and basis pass through x87. The UV pair is a bit copy.
void HardwareVertexFormatterD3D10::Pack(int stream, void* dest, const MeshVertex& v) const {
    auto* out = static_cast<uint8_t*>(dest);
    if (stream) return PackInstance(out, v);
    Float3(out, v.position);
    Store(out+12, v.blendIndices);
    Store(out+16, v.blendWeights);
    Float3(out+20, v.normal);
    Float3(out+32, v.tangent);
    Float3(out+44, v.binormal);
    Store(out+56, v.uv);
}

} // namespace gpg::gal
