#pragma once
#include "Geometry.h"
#include <cstdint>
#include <memory>

namespace gpg::gal {

class VertexFormat;

void Short4N(uint8_t* out,const Vector3& v);                                   // 0xa12bd0

// The formatter consumes both streams from one unpacked, pointer-free record.
// D3D9 uses a 44-byte instance stream even for a 36-byte fixed-weight vertex.
struct MeshVertex {
    Vector3 position;
    uint8_t blendIndices[4], blendWeights[4];
    Vector3 normal, tangent, binormal;
    float uv[2];
    uint8_t instanceBytes[4];
    float instanceData[10];
};
static_assert(sizeof(MeshVertex) == 108);

class MeshFormatter {
public:
    static bool hardwareInstancing; // 0x151ffa5. Cleared by /softwareinstancing.
    static bool allowFloat16;       // 0x151deef
    static bool CanFloat16();       // 0xb99410
    static bool CanInstance9();     // 0xb99440
    static const MeshFormatter* Select(int influences); // 0xb99470

    virtual ~MeshFormatter() = default;
    virtual bool Supports(int influences) const = 0;
    virtual std::shared_ptr<VertexFormat> Format() const = 0;
    virtual std::shared_ptr<VertexFormat> FormatWithStream2() const = 0;
    virtual unsigned Stride(int stream) const = 0;
    virtual void Pack(int stream, void* dest, const MeshVertex&) const = 0;
};

class HardwareVertexFormatterFW_D3D9 final : public MeshFormatter {
public:
    bool Supports(int influences) const override;
    std::shared_ptr<VertexFormat> Format() const override;
    std::shared_ptr<VertexFormat> FormatWithStream2() const override;
    unsigned Stride(int stream) const override;
    void Pack(int stream, void* dest, const MeshVertex&) const override;
};

class HardwareVertexFormatterVW_D3D9 final : public MeshFormatter {
public:
    bool Supports(int influences) const override;
    std::shared_ptr<VertexFormat> Format() const override;
    std::shared_ptr<VertexFormat> FormatWithStream2() const override;
    unsigned Stride(int stream) const override;
    void Pack(int stream, void* dest, const MeshVertex&) const override;
};

class HardwareVertexFormatterD3D10 final : public MeshFormatter {
public:
    bool Supports(int influences) const override;
    std::shared_ptr<VertexFormat> Format() const override;
    std::shared_ptr<VertexFormat> FormatWithStream2() const override;
    unsigned Stride(int stream) const override;
    void Pack(int stream, void* dest, const MeshVertex&) const override;
};

} // namespace gpg::gal
