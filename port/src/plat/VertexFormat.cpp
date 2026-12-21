#include "gpg/VertexFormat.h"
#include <cstring>
#include <iterator>
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>
#include <d3d10effect.h>

namespace gpg::gal {
namespace {
#include "VertexDeclarations.inc"
} // namespace

VertexFormat::~VertexFormat() = default;

void VertexFormat::Include(unsigned stream, uint32_t end) {
    if (stream >= strides_.size()) strides_.resize(stream+1);
    if (strides_[stream] < end) strides_[stream] = end;
}

const D3DVERTEXELEMENT9* VertexFormatD3D9::Declaration(unsigned type) { // 0xbad560
    return declarations[type];
}

// 0xbad4c0. Unused and unrecognized types contribute no bytes.
uint32_t VertexFormatD3D9::ElementSize(unsigned type) {
    switch (type) {
    case D3DDECLTYPE_FLOAT1:
    case D3DDECLTYPE_D3DCOLOR:
    case D3DDECLTYPE_UBYTE4:
    case D3DDECLTYPE_SHORT2:
    case D3DDECLTYPE_UBYTE4N:
    case D3DDECLTYPE_SHORT2N:
    case D3DDECLTYPE_USHORT2N:
    case D3DDECLTYPE_UDEC3:
    case D3DDECLTYPE_DEC3N:
    case D3DDECLTYPE_FLOAT16_2:
        return 4;
    case D3DDECLTYPE_FLOAT2:
    case D3DDECLTYPE_SHORT4:
    case D3DDECLTYPE_SHORT4N:
    case D3DDECLTYPE_USHORT4N:
    case D3DDECLTYPE_FLOAT16_4:
        return 8;
    case D3DDECLTYPE_FLOAT3: return 12;
    case D3DDECLTYPE_FLOAT4: return 16;
    default: return 0;
    }
}

VertexFormatD3D9::VertexFormatD3D9(unsigned type, IDirect3DVertexDeclaration9* decl) // 0xbad230
    : VertexFormatD3D9() {
    Reset(type, decl);
}

VertexFormatD3D9::~VertexFormatD3D9() { Release(); } // 0xbad210, 0xbad290

void VertexFormatD3D9::Release() { // 0xbad530, 0xbad570
    if (declaration_) declaration_->Release();
    declaration_ = nullptr;
    type_ = Empty;
}

void VertexFormatD3D9::Reset(unsigned type, IDirect3DVertexDeclaration9* decl) { // 0xbad310
    Release();
    declaration_ = decl;
    type_ = type;
    strides_.clear();
    constexpr D3DVERTEXELEMENT9 end = D3DDECL_END();
    for (auto p = Declaration(type); std::memcmp(p, &end, sizeof end); ++p)
        Include(p->Stream, p->Offset + ElementSize(p->Type));
}

const D3D10_INPUT_ELEMENT_DESC* VertexFormatD3D10::Elements(unsigned type) { // 0xbb8cc0
    return inputs[type].elements;
}
unsigned VertexFormatD3D10::ElementCount(unsigned type) { // 0xbb8cd0
    return inputs[type].count;
}

// 0xbb8be0. This is the game's vertex element whitelist. Even some valid
// DXGI texture formats have no corresponding vertex element size here.
uint32_t VertexFormatD3D10::ElementSize(unsigned format) {
    switch (format) {
    case 2: case 3: case 4:
        return 16;
    case 6: case 7: case 8:
        return 12;
    case 10: case 11: case 12: case 13: case 14: case 16: case 17: case 18:
        return 8;
    case 28: case 30: case 31: case 32: case 34: case 35: case 36: case 37:
    case 38: case 41: case 42: case 43: case 68: case 69: case 87: case 88:
        return 4;
    case 49: case 50: case 51: case 52: case 54: case 56: case 57: case 58:
    case 59: case 85: case 86:
        return 2;
    default: return 0;
    }
}

VertexFormatD3D10::VertexFormatD3D10(unsigned type, ID3D10InputLayout* layout) // 0xbb8a00
    : VertexFormatD3D10() {
    Reset(type, layout);
}

VertexFormatD3D10::~VertexFormatD3D10() { Release(); } // 0xbb89e0, 0xbb8a60

void VertexFormatD3D10::Release() { // 0xbb8c90
    if (layout_) layout_->Release();
    layout_ = nullptr;
    type_ = Empty;
}

void VertexFormatD3D10::Reset(unsigned type, ID3D10InputLayout* layout) { // 0xbb8ae0
    Release();
    layout_ = layout;
    type_ = type;
    strides_.clear();
    const auto* p = Elements(type);
    for (unsigned i = 0; i < ElementCount(type); ++i, ++p)
        Include(p->InputSlot, p->AlignedByteOffset + ElementSize(p->Format));
}

// 0xb9f0c0. Always create all 19 wrappers, even when a declaration fails.
void VertexFormats9::Initialize(IDirect3DDevice9* device) {
    formats_.reserve(VertexFormat::Count);
    for (unsigned i = 0; i < VertexFormat::Count; ++i) {
        IDirect3DVertexDeclaration9* decl = nullptr;
        device->CreateVertexDeclaration(VertexFormatD3D9::Declaration(i), &decl);
        formats_.push_back(std::make_shared<VertexFormatD3D9>(i, decl));
    }
}

std::shared_ptr<VertexFormat> VertexFormats9::GetVertexFormat(unsigned type) const { // 0xb9c6f0
    return formats_[type];
}

VertexFormats9::~VertexFormats9() { // 0xb9ff60, 0xba3160
    // Destroy references from first to last regardless of STL destruction order.
    for (auto& format : formats_) format.reset();
}

std::shared_ptr<VertexFormat> GetVertexFormat10(ID3D10Device* device, ID3D10Effect* effect,
                                              unsigned type) { // 0xbb1200
    D3D10_PASS_DESC desc{};
    effect->GetTechniqueByIndex(type)->GetPassByIndex(0)->GetDesc(&desc);
    ID3D10InputLayout* layout = nullptr;
    device->CreateInputLayout(VertexFormatD3D10::Elements(type), VertexFormatD3D10::ElementCount(type),
                              desc.pIAInputSignature, desc.IAInputSignatureSize, &layout);
    return std::make_shared<VertexFormatD3D10>(type, layout);
}

} // namespace gpg::gal
