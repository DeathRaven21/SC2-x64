#pragma once
#include <cstdint>
#include <windows.h>
#include <d3d9.h>
#include <d3dx9math.h>

struct ID3DXEffectStateManager;
struct ID3D10Device;
struct ID3D10RasterizerState;
struct ID3D10DepthStencilState;
struct ID3D10BlendState;
struct ID3D10SamplerState;

namespace gpg::gal {

class PipelineState {
protected:
    PipelineState() = default;
public:
    PipelineState(const PipelineState&) = delete;
    PipelineState& operator=(const PipelineState&) = delete;
    virtual ~PipelineState() = default;                            // 0xba9640
    virtual void Defaults() = 0;
    virtual void Invalidate() = 0;
    virtual void ClearTextures() = 0;
    virtual void ClearTexture(DWORD stage) = 0;
    virtual void SetWireframe(bool enable) = 0;
    virtual void SetColorWrite(bool color, bool alpha) = 0;
    virtual void SetFog(bool enable, const D3DMATRIX* projection, float start, float end, D3DCOLOR color) = 0;
    virtual void SetClipPlane(DWORD index, bool enable, const D3DXVECTOR3* point,
                      const D3DXVECTOR3* normal, const D3DXMATRIX* transform) = 0;
    virtual void BeforeTechnique() = 0;
    virtual void AfterTechnique() = 0;
};

class PipelineStateD3D9 final : public PipelineState {
    ID3DXEffectStateManager* manager_;
    DWORD colorMask_ = 15, clipMask_ = 0;
public:
    explicit PipelineStateD3D9(IDirect3DDevice9*);
    ~PipelineStateD3D9() override;
    ID3DXEffectStateManager* StateManager() const { return manager_; }
    void Defaults() override;
    void Invalidate() override;
    void ClearTextures() override;
    void ClearTexture(DWORD stage) override;
    void SetWireframe(bool enable) override;
    void SetColorWrite(bool color, bool alpha) override;
    void SetFog(bool enable, const D3DMATRIX* projection, float start, float end, D3DCOLOR color) override;
    void SetClipPlane(DWORD index, bool enable, const D3DXVECTOR3* point,
                      const D3DXVECTOR3* normal, const D3DXMATRIX* transform) override;
    void BeforeTechnique() override;
    void AfterTechnique() override {}                                       // 0xb9db00
};

class PipelineStateD3D10 final : public PipelineState {
    struct States {
        ID3D10RasterizerState* raster = nullptr;
        ID3D10DepthStencilState* depth = nullptr;
        ID3D10BlendState* blend = nullptr;
    };
    ID3D10Device* device_;
    States initial_, technique_;
    ID3D10SamplerState* sampler_ = nullptr;
    void CreateStates(States&, bool technique);
    void Bind(const States&);
public:
    explicit PipelineStateD3D10(ID3D10Device*);
    ~PipelineStateD3D10() override;
    void Defaults() override;
    void Invalidate() override {}                                          // 0xbb2170
    void ClearTextures() override;
    void ClearTexture(DWORD) override;
    void SetFog(bool,const D3DMATRIX*,float,float,D3DCOLOR) override {}      // 0xbafd50
    void SetWireframe(bool) override {}                                    // 0xbafd60
    void SetColorWrite(bool,bool) override {}                              // 0xbafd70
    void SetClipPlane(DWORD,bool,const D3DXVECTOR3*,const D3DXVECTOR3*,const D3DXMATRIX*) override {} // 0xbafd80
    void BeforeTechnique() override;
    void AfterTechnique() override {}                                      // 0xbb24b0
};

} // namespace gpg::gal
