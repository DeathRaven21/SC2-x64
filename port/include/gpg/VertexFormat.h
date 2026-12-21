#pragma once
#include <cstdint>
#include <memory>
#include <vector>

struct IDirect3DDevice9;
struct IDirect3DVertexDeclaration9;
struct _D3DVERTEXELEMENT9;
struct ID3D10Device;
struct ID3D10Effect;
struct ID3D10InputLayout;
struct D3D10_INPUT_ELEMENT_DESC;

namespace gpg::gal {

class VertexFormat {
protected:
    VertexFormat() = default;
    void Include(unsigned stream, uint32_t end);
    unsigned type_ = Empty;
    std::vector<uint32_t> strides_;
public:
    static constexpr unsigned Empty = 18, Count = 19;
    VertexFormat(const VertexFormat&) = delete;
    VertexFormat& operator=(const VertexFormat&) = delete;
    virtual ~VertexFormat() = 0; // 0xbad1a0
    unsigned Type() const { return type_; }
    const std::vector<uint32_t>& Strides() const { return strides_; }
};

// The constructors and Reset take ownership of the supplied COM reference.
// Release invalidates the handle and type while preserving the old strides.
class VertexFormatD3D9 final : public VertexFormat {
    IDirect3DVertexDeclaration9* declaration_ = nullptr;
public:
    VertexFormatD3D9() = default; // 0xbad1f0
    VertexFormatD3D9(unsigned type, IDirect3DVertexDeclaration9*);
    ~VertexFormatD3D9() override;
    void Reset(unsigned type, IDirect3DVertexDeclaration9*);
    void Release();
    IDirect3DVertexDeclaration9* Native() const { return declaration_; } // 0xbad550
    static const _D3DVERTEXELEMENT9* Declaration(unsigned type);
    static uint32_t ElementSize(unsigned declType);
};

class VertexFormatD3D10 final : public VertexFormat {
    ID3D10InputLayout* layout_ = nullptr;
public:
    VertexFormatD3D10() = default; // 0xbb89c0
    VertexFormatD3D10(unsigned type, ID3D10InputLayout*);
    ~VertexFormatD3D10() override;
    void Reset(unsigned type, ID3D10InputLayout*);
    void Release();
    ID3D10InputLayout* Native() const { return layout_; } // 0xbb8cb0
    static const D3D10_INPUT_ELEMENT_DESC* Elements(unsigned type);
    static unsigned ElementCount(unsigned type);
    static uint32_t ElementSize(unsigned format);
};

// D3D9 populates a per-device cache at initialization. D3D10 obtains the
// selected technique's first pass signature on each request.
class VertexFormats9 {
    std::vector<std::shared_ptr<VertexFormatD3D9>> formats_;
public:
    VertexFormats9() = default;
    VertexFormats9(const VertexFormats9&) = delete;
    VertexFormats9& operator=(const VertexFormats9&) = delete;
    ~VertexFormats9();
    void Initialize(IDirect3DDevice9*);
    std::shared_ptr<VertexFormat> GetVertexFormat(unsigned type) const;
};

std::shared_ptr<VertexFormat> GetVertexFormat10(ID3D10Device*, ID3D10Effect*, unsigned type);

} // namespace gpg::gal
