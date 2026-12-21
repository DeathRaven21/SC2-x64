#pragma once
#include "GraphicsDevice.h"
#include "DrawCommands.h"

struct IDirect3DTexture9;
struct IDirect3DCubeTexture9;
struct ID3D10Texture2D;
struct ID3D10ShaderResourceView;

namespace gpg::gal {

template<class C>
class OutputTarget {
protected:
    C context_;
    OutputTarget() = default;
    explicit OutputTarget(const C& c) : context_(c) {}
public:
    OutputTarget(const OutputTarget&) = delete;
    OutputTarget& operator=(const OutputTarget&) = delete;
    virtual ~OutputTarget() = default;
    const C& GetContext() const { return context_; }
};

class CubeRenderTarget : public OutputTarget<CubeRenderTargetContext> {
protected:
    using OutputTarget::OutputTarget;
};

class RenderTarget : public OutputTarget<RenderTargetContext> {
protected:
    using OutputTarget::OutputTarget;
public:
    virtual void Bind(uint32_t stage) = 0;
    virtual void* GetDC() const = 0;
    virtual bool QueryFlag() const { return false; }
};

class DepthStencilTarget : public OutputTarget<DepthStencilTargetContext> {
protected:
    using OutputTarget::OutputTarget;
public:
    virtual void Bind(uint32_t stage) = 0;
    virtual bool QueryFlag() const { return false; }
};

// Constructors adopt the supplied surface or texture reference. The device
// remains borrowed, as in TextureAccess9.
class CubeRenderTargetD3D9 final : public CubeRenderTarget {
    IDirect3DCubeTexture9* texture_;
    IDirect3DSurface9* faces_[6]{};
public:
    CubeRenderTargetD3D9(const CubeRenderTargetContext&, IDirect3DCubeTexture9*);
    ~CubeRenderTargetD3D9() override;
    void Reset();
    IDirect3DCubeTexture9* Native() const { return texture_; }
    IDirect3DSurface9* Face(uint32_t i) const { return faces_[i]; }
};

class RenderTargetD3D9 final : public RenderTarget {
    IDirect3DDevice9* device_;
    IDirect3DSurface9* surface_ = nullptr;
    IDirect3DTexture9* texture_ = nullptr;
    void ReadSize();
public:
    RenderTargetD3D9(IDirect3DDevice9*, IDirect3DSurface9*);
    RenderTargetD3D9(IDirect3DDevice9*, const RenderTargetContext&, IDirect3DSurface9*);
    RenderTargetD3D9(IDirect3DDevice9*, const RenderTargetContext&, IDirect3DTexture9*);
    ~RenderTargetD3D9() override;
    void Reset();
    void Bind(uint32_t stage) override;
    void* GetDC() const override;
    IDirect3DSurface9* Surface() const { return surface_; }
    IDirect3DTexture9* Native() const { return texture_; }
};

class DepthStencilTargetD3D9 final : public DepthStencilTarget {
    IDirect3DDevice9* device_;
    IDirect3DSurface9* surface_ = nullptr;
    IDirect3DTexture9* texture_ = nullptr;
public:
    DepthStencilTargetD3D9(IDirect3DDevice9*, const DepthStencilTargetContext&, IDirect3DSurface9*);
    DepthStencilTargetD3D9(IDirect3DDevice9*, const DepthStencilTargetContext&, IDirect3DTexture9*);
    ~DepthStencilTargetD3D9() override;
    void Reset();
    void Bind(uint32_t stage) override;
    IDirect3DSurface9* Surface() const { return surface_; }
    IDirect3DTexture9* Native() const { return texture_; }
};

uint32_t TargetFormat9(uint32_t gal);
uint32_t DepthFormat9(uint32_t gal);
std::shared_ptr<RenderTargetD3D9> CreateRenderTarget9(IDirect3DDevice9*, const RenderTargetContext&);
std::shared_ptr<CubeRenderTargetD3D9> CreateCubeRenderTarget9(IDirect3DDevice9*, const CubeRenderTargetContext&);
std::shared_ptr<DepthStencilTargetD3D9> CreateDepthStencilTarget9(IDirect3DDevice9*, const DepthStencilTargetContext&);
Surfaces9 ResolveSurfaces9(const OutputContext&);

// 0xbb1020 creates only an empty context. No native cube or views are allocated.
class CubeRenderTargetD3D10 final : public CubeRenderTarget {};

class RenderTargetD3D10 final : public RenderTarget {
    ID3D10Texture2D* texture_;
    ID3D10RenderTargetView* target_;
    ID3D10ShaderResourceView* shader_;
public:
    RenderTargetD3D10(ID3D10Texture2D*, ID3D10RenderTargetView*, ID3D10ShaderResourceView*);
    RenderTargetD3D10(const RenderTargetContext&, ID3D10Texture2D*, ID3D10RenderTargetView*, ID3D10ShaderResourceView*);
    ~RenderTargetD3D10() override;
    void Reset();
    void Bind(uint32_t) override {} // 0xbb8080
    void* GetDC() const override { return nullptr; } // 0xbb7d90
    ID3D10Texture2D* Native() const { return texture_; }
    ID3D10RenderTargetView* Target() const { return target_; }
    ID3D10ShaderResourceView* View() const { return shader_; }
};

class DepthStencilTargetD3D10 final : public DepthStencilTarget {
    ID3D10Texture2D* texture_;
    ID3D10DepthStencilView* target_;
    ID3D10ShaderResourceView* shader_;
public:
    DepthStencilTargetD3D10(const DepthStencilTargetContext&, ID3D10Texture2D*, ID3D10DepthStencilView*,
                            ID3D10ShaderResourceView*);
    ~DepthStencilTargetD3D10() override;
    void Reset();
    void Bind(uint32_t) override {} // 0xbafbe0
    ID3D10Texture2D* Native() const { return texture_; }
    ID3D10DepthStencilView* Target() const { return target_; }
    ID3D10ShaderResourceView* View() const { return shader_; }
};

uint32_t TargetFormat10(uint32_t gal);
uint32_t DepthFormat10(uint32_t gal);
uint32_t RenderFormat10(uint32_t dxgi);
std::shared_ptr<RenderTargetD3D10> CreateRenderTarget10(ID3D10Device*, const RenderTargetContext&);
std::shared_ptr<CubeRenderTargetD3D10> CreateCubeRenderTarget10(const CubeRenderTargetContext&);
std::shared_ptr<DepthStencilTargetD3D10> CreateDepthStencilTarget10(ID3D10Device*, const DepthStencilTargetContext&);
Views10 ResolveViews10(const OutputContext&);

} // namespace gpg::gal
