#pragma once
#include "GraphicsContext.h"
#include <optional>

struct IDirect3DDevice9;
struct IDirect3DSurface9;
struct IDirect3DVertexDeclaration9;
struct IDirect3DVertexBuffer9;
struct IDirect3DIndexBuffer9;
struct ID3D10Device;
struct ID3D10RenderTargetView;
struct ID3D10DepthStencilView;
struct ID3D10InputLayout;
struct ID3D10Buffer;

namespace gpg::gal {

// The native views are borrowed. Their owners must retain the OutputContext
// while bound. An existing target can hold a null surface after a device loss.
struct Surfaces9 {
    std::optional<IDirect3DSurface9*> first, second, cubeFace, depth;
};

class DrawCommands9 {
    IDirect3DDevice9* device_;
    IDirect3DSurface9* first_ = nullptr;
    IDirect3DSurface9* second_ = nullptr;
    IDirect3DSurface9* depth_ = nullptr;
public:
    explicit DrawCommands9(IDirect3DDevice9* d) : device_(d) {}
    void Bind(const Surfaces9&);
    void Clear(bool color, bool depth, bool stencil, uint32_t argb, float z, uint32_t mask);
    bool SetLayout(IDirect3DVertexDeclaration9*);
    void SetVertexBuffer(uint32_t stream, IDirect3DVertexBuffer9*, const VertexBufferContext&,
                         uint32_t frequency, uint32_t startVertex);
    void UnsetVertexBuffer(uint32_t stream);
    void SetIndexBuffer(IDirect3DIndexBuffer9*);
    void UnsetIndexBuffer();
    void Draw(const DrawContext&);
    void DrawIndexed(const DrawIndexedContext&);
};

struct Views10 {
    ID3D10RenderTargetView* first;
    ID3D10DepthStencilView* depth;
};

class DrawCommands10 {
    ID3D10Device* device_;
    uint32_t frequencies_[16]{};
public:
    explicit DrawCommands10(ID3D10Device* d) : device_(d) {}
    void Bind(Views10);
    void Clear(Views10, bool color, bool depth, bool stencil, uint32_t argb, float z, uint32_t mask);
    bool SetLayout(ID3D10InputLayout*);
    void SetVertexBuffer(uint32_t stream, ID3D10Buffer*, const VertexBufferContext&,
                         uint32_t frequency, uint32_t startVertex);
    void SetIndexBuffer(ID3D10Buffer*, const IndexBufferContext&);
    void UnsetVertexBuffer(uint32_t) {}         // 0xbafd30
    void UnsetIndexBuffer() {}                  // 0xbafd40
    void Draw(const DrawContext&);
    void DrawIndexed(const DrawIndexedContext&);
};

} // namespace gpg::gal
