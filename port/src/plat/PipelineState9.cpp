#include "gpg/PipelineState.h"
#include "../gpg/FloatMath.h"
#include "ClipPlane9.h"
#include <d3dx9effect.h>
#include <array>
#include <atomic>
#include <cstring>

namespace gpg::gal {
namespace {

constexpr GUID unknownId = {0,0,0,{0xc0,0,0,0,0,0,0,0x46}};
constexpr GUID stateId = {0x79aab587,0x6dbc,0x4fa7,{0x82,0xde,0x37,0xfa,0x17,0x81,0xc5,0xce}};

struct StateCache {
    std::array<DWORD,512> values;
    StateCache() { Invalidate(); }
    void Invalidate() { values.fill(0xfffffffeu); }
    bool Change(unsigned index, DWORD value) {
        if (index >= values.size()) return true;
        if (values[index] == value) return false;
        // The cache changes even if the subsequent device call fails.
        values[index] = value;
        return true;
    }
};

// Owned by the pipeline and any effects which have retained the COM object.
// The device and cached shader identities are borrowed.
class StateManagerD3D9 final : public ID3DXEffectStateManager {
    std::atomic<ULONG> refs_{0};
    IDirect3DDevice9* d_;
    StateCache render_, samplers_[16], stages_[8];
    IDirect3DVertexShader9* vs_ = nullptr;
    IDirect3DPixelShader9* ps_ = nullptr;
    DWORD fvf_ = 0;
public:
    explicit StateManagerD3D9(IDirect3DDevice9* d) : d_(d) {} // 0xba9660
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) noexcept override { // 0xba9780
        if (id != unknownId && id != stateId) {
            *out = nullptr;
            return E_NOINTERFACE;
        }
        *out = static_cast<ID3DXEffectStateManager*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() noexcept override { return ++refs_; } // 0xba97e0
    ULONG STDMETHODCALLTYPE Release() noexcept override { // 0xba9800
        ULONG n = --refs_;
        if (!n) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE t, DWORD v) noexcept override { // 0xba9840
        return render_.Change(t,v) ? d_->SetRenderState(t,v) : S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetSamplerState(DWORD i, D3DSAMPLERSTATETYPE t, DWORD v) noexcept override { // 0xba9880
        return i >= 16 || samplers_[i].Change(t,v) ? d_->SetSamplerState(i,t,v) : S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetTextureStageState(DWORD i, D3DTEXTURESTAGESTATETYPE t, DWORD v) noexcept override { // 0xba98d0
        return i >= 8 || stages_[i].Change(t,v) ? d_->SetTextureStageState(i,t,v) : S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetTexture(DWORD i, IDirect3DBaseTexture9* t) noexcept override { // 0xba9930
        return d_->SetTexture(i,t);
    }
    HRESULT STDMETHODCALLTYPE SetVertexShader(IDirect3DVertexShader9* p) noexcept override { // 0xba9950
        if (p==vs_) return S_OK;
        vs_=p;
        return d_->SetVertexShader(p);
    }
    HRESULT STDMETHODCALLTYPE SetPixelShader(IDirect3DPixelShader9* p) noexcept override { // 0xba9980
        if (p==ps_) return S_OK;
        ps_=p;
        return d_->SetPixelShader(p);
    }
    HRESULT STDMETHODCALLTYPE SetFVF(DWORD v) noexcept override { // 0xba99b0
        if (v==fvf_) return S_OK;
        fvf_=v;
        return d_->SetFVF(v);
    }
    HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE t,const D3DMATRIX* m) noexcept override {
        return d_->SetTransform(t,m); // 0xba99e0
    }
    HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL9* m) noexcept override { return d_->SetMaterial(m); } // 0xba9a00
    HRESULT STDMETHODCALLTYPE SetLight(DWORD i,const D3DLIGHT9* light) noexcept override { return d_->SetLight(i,light); } // 0xba9a20
    HRESULT STDMETHODCALLTYPE LightEnable(DWORD i,BOOL on) noexcept override { return d_->LightEnable(i,on); } // 0xba9a40
    HRESULT STDMETHODCALLTYPE SetNPatchMode(float n) noexcept override { return d_->SetNPatchMode(LoadX87(n)); } // 0xba9a60
    HRESULT SetClipPlane(DWORD i,const float* plane) { return d_->SetClipPlane(i,plane); } // 0xba9a80
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantF(UINT i,const float* p,UINT n) noexcept override {
        return d_->SetVertexShaderConstantF(i,p,n); // 0xba9aa0
    }
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantI(UINT i,const int* p,UINT n) noexcept override {
        return d_->SetVertexShaderConstantI(i,p,n); // 0xba9ac0
    }
    HRESULT STDMETHODCALLTYPE SetVertexShaderConstantB(UINT i,const BOOL* p,UINT n) noexcept override {
        return d_->SetVertexShaderConstantB(i,p,n); // 0xba9ae0
    }
    HRESULT STDMETHODCALLTYPE SetPixelShaderConstantF(UINT i,const float* p,UINT n) noexcept override {
        return d_->SetPixelShaderConstantF(i,p,n); // 0xba9b00
    }
    HRESULT STDMETHODCALLTYPE SetPixelShaderConstantI(UINT i,const int* p,UINT n) noexcept override {
        return d_->SetPixelShaderConstantI(i,p,n); // 0xba9b20
    }
    HRESULT STDMETHODCALLTYPE SetPixelShaderConstantB(UINT i,const BOOL* p,UINT n) noexcept override {
        return d_->SetPixelShaderConstantB(i,p,n); // 0xba9b40
    }
    void Invalidate() { // 0xba9b60
        render_.Invalidate();
        for (auto& sampler:samplers_) sampler.Invalidate();
        for (auto& stage:stages_) stage.Invalidate();
        vs_=reinterpret_cast<IDirect3DVertexShader9*>(uintptr_t(0x7fffffff));
        ps_=reinterpret_cast<IDirect3DPixelShader9*>(uintptr_t(0x7fffffff));
        fvf_=0;
    }
};

DWORD FloatBits(float f) {
    DWORD bits;
    std::memcpy(&bits,&f,sizeof f);
    return bits;
}
} // namespace

PipelineStateD3D9::PipelineStateD3D9(IDirect3DDevice9* d) : manager_(new StateManagerD3D9(d)) {
    manager_->AddRef(); // 0xba9c30
}
PipelineStateD3D9::~PipelineStateD3D9() { manager_->Release(); } // 0xba9ce0

// 0xba9d40. The order and second write to stage zero are observable.
void PipelineStateD3D9::Defaults() {
    manager_->SetRenderState(D3DRS_ZENABLE,1);
    manager_->SetRenderState(D3DRS_FILLMODE,3);
    manager_->SetRenderState(D3DRS_SHADEMODE,2);
    manager_->SetRenderState(D3DRS_ZWRITEENABLE,1);
    manager_->SetRenderState(D3DRS_ALPHATESTENABLE,0);
    manager_->SetRenderState(D3DRS_LASTPIXEL,1);
    manager_->SetRenderState(D3DRS_SRCBLEND,2);
    manager_->SetRenderState(D3DRS_DESTBLEND,1);
    manager_->SetRenderState(D3DRS_CULLMODE,1);
    manager_->SetRenderState(D3DRS_ZFUNC,4);
    manager_->SetRenderState(D3DRS_ALPHAREF,0);
    manager_->SetRenderState(D3DRS_ALPHAFUNC,8);
    manager_->SetRenderState(D3DRS_DITHERENABLE,0);
    manager_->SetRenderState(D3DRS_ALPHABLENDENABLE,0);
    manager_->SetRenderState(D3DRS_FOGENABLE,0);
    manager_->SetRenderState(D3DRS_SPECULARENABLE,0);
    manager_->SetRenderState(D3DRS_FOGCOLOR,0);
    manager_->SetRenderState(D3DRS_FOGTABLEMODE,0);
    manager_->SetRenderState(D3DRS_FOGSTART,0);
    manager_->SetRenderState(D3DRS_FOGEND,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_FOGDENSITY,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_RANGEFOGENABLE,0);
    manager_->SetRenderState(D3DRS_STENCILENABLE,0);
    manager_->SetRenderState(D3DRS_STENCILFAIL,1);
    manager_->SetRenderState(D3DRS_STENCILZFAIL,1);
    manager_->SetRenderState(D3DRS_STENCILPASS,1);
    manager_->SetRenderState(D3DRS_STENCILFUNC,8);
    manager_->SetRenderState(D3DRS_STENCILREF,0);
    manager_->SetRenderState(D3DRS_STENCILMASK,~0u);
    manager_->SetRenderState(D3DRS_STENCILWRITEMASK,~0u);
    manager_->SetRenderState(D3DRS_TEXTUREFACTOR,0);
    manager_->SetRenderState(D3DRS_WRAP0,0);
    manager_->SetRenderState(D3DRS_WRAP1,0);
    manager_->SetRenderState(D3DRS_WRAP2,0);
    manager_->SetRenderState(D3DRS_WRAP3,0);
    manager_->SetRenderState(D3DRS_WRAP4,0);
    manager_->SetRenderState(D3DRS_WRAP5,0);
    manager_->SetRenderState(D3DRS_WRAP6,0);
    manager_->SetRenderState(D3DRS_WRAP7,0);
    manager_->SetRenderState(D3DRS_CLIPPING,1);
    manager_->SetRenderState(D3DRS_LIGHTING,1);
    manager_->SetRenderState(D3DRS_AMBIENT,0);
    manager_->SetRenderState(D3DRS_FOGVERTEXMODE,0);
    manager_->SetRenderState(D3DRS_COLORVERTEX,1);
    manager_->SetRenderState(D3DRS_LOCALVIEWER,0);
    manager_->SetRenderState(D3DRS_NORMALIZENORMALS,1);
    manager_->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE,1);
    manager_->SetRenderState(D3DRS_SPECULARMATERIALSOURCE,2);
    manager_->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE,0);
    manager_->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE,0);
    manager_->SetRenderState(D3DRS_VERTEXBLEND,0);
    manager_->SetRenderState(D3DRS_CLIPPLANEENABLE,0);
    manager_->SetRenderState(D3DRS_POINTSIZE,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_POINTSIZE_MIN,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_POINTSPRITEENABLE,0);
    manager_->SetRenderState(D3DRS_POINTSCALEENABLE,0);
    manager_->SetRenderState(D3DRS_POINTSCALE_A,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_POINTSCALE_B,0);
    manager_->SetRenderState(D3DRS_POINTSCALE_C,0);
    manager_->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS,1);
    manager_->SetRenderState(D3DRS_MULTISAMPLEMASK,~0u);
    manager_->SetRenderState(D3DRS_PATCHEDGESTYLE,0);
    manager_->SetRenderState(D3DRS_POINTSIZE_MAX,FloatBits(64.0f));
    manager_->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE,0);
    manager_->SetRenderState(D3DRS_COLORWRITEENABLE,0xf);
    manager_->SetRenderState(D3DRS_TWEENFACTOR,0);
    manager_->SetRenderState(D3DRS_BLENDOP,1);
    manager_->SetRenderState(D3DRS_POSITIONDEGREE,3);
    manager_->SetRenderState(D3DRS_NORMALDEGREE,1);
    manager_->SetRenderState(D3DRS_SCISSORTESTENABLE,0);
    manager_->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS,0);
    manager_->SetRenderState(D3DRS_ANTIALIASEDLINEENABLE,0);
    manager_->SetRenderState(D3DRS_MINTESSELLATIONLEVEL,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_MAXTESSELLATIONLEVEL,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_ADAPTIVETESS_X,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_ADAPTIVETESS_Y,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_ADAPTIVETESS_Z,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_ADAPTIVETESS_W,FloatBits(1.0f));
    manager_->SetRenderState(D3DRS_ENABLEADAPTIVETESSELLATION,0);
    manager_->SetRenderState(D3DRS_TWOSIDEDSTENCILMODE,0);
    manager_->SetRenderState(D3DRS_CCW_STENCILFAIL,1);
    manager_->SetRenderState(D3DRS_CCW_STENCILZFAIL,1);
    manager_->SetRenderState(D3DRS_CCW_STENCILPASS,1);
    manager_->SetRenderState(D3DRS_CCW_STENCILFUNC,8);
    manager_->SetRenderState(D3DRS_COLORWRITEENABLE1,0xf);
    manager_->SetRenderState(D3DRS_COLORWRITEENABLE2,0xf);
    manager_->SetRenderState(D3DRS_COLORWRITEENABLE3,0xf);
    manager_->SetRenderState(D3DRS_BLENDFACTOR,~0u);
    manager_->SetRenderState(D3DRS_SRGBWRITEENABLE,0);
    manager_->SetRenderState(D3DRS_DEPTHBIAS,0);
    manager_->SetRenderState(D3DRS_WRAP8,0);
    manager_->SetRenderState(D3DRS_WRAP9,0);
    manager_->SetRenderState(D3DRS_WRAP10,0);
    manager_->SetRenderState(D3DRS_WRAP11,0);
    manager_->SetRenderState(D3DRS_WRAP12,0);
    manager_->SetRenderState(D3DRS_WRAP13,0);
    manager_->SetRenderState(D3DRS_WRAP14,0);
    manager_->SetRenderState(D3DRS_WRAP15,0);
    manager_->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE,0);
    manager_->SetRenderState(D3DRS_SRCBLENDALPHA,2);
    manager_->SetRenderState(D3DRS_DESTBLENDALPHA,1);
    manager_->SetRenderState(D3DRS_BLENDOPALPHA,1);
    for (DWORD i=0; i<16; ++i) {
        manager_->SetSamplerState(i,D3DSAMP_ADDRESSU,1);
        manager_->SetSamplerState(i,D3DSAMP_ADDRESSV,1);
        manager_->SetSamplerState(i,D3DSAMP_ADDRESSW,1);
        manager_->SetSamplerState(i,D3DSAMP_BORDERCOLOR,0);
        manager_->SetSamplerState(i,D3DSAMP_MAGFILTER,2);
        manager_->SetSamplerState(i,D3DSAMP_MINFILTER,2);
        manager_->SetSamplerState(i,D3DSAMP_MIPFILTER,0);
        manager_->SetSamplerState(i,D3DSAMP_MIPMAPLODBIAS,0);
        manager_->SetSamplerState(i,D3DSAMP_MAXMIPLEVEL,0);
        manager_->SetSamplerState(i,D3DSAMP_MAXANISOTROPY,1);
        manager_->SetSamplerState(i,D3DSAMP_SRGBTEXTURE,0);
        manager_->SetSamplerState(i,D3DSAMP_ELEMENTINDEX,0);
        manager_->SetSamplerState(i,D3DSAMP_DMAPOFFSET,0x100);
    }
    for (DWORD i=0; i<8; ++i) {
        manager_->SetTextureStageState(i,D3DTSS_COLOROP,1);
        manager_->SetTextureStageState(i,D3DTSS_COLORARG1,2);
        manager_->SetTextureStageState(i,D3DTSS_COLORARG2,1);
        manager_->SetTextureStageState(i,D3DTSS_ALPHAOP,1);
        manager_->SetTextureStageState(i,D3DTSS_ALPHAARG1,2);
        manager_->SetTextureStageState(i,D3DTSS_ALPHAARG2,1);
        manager_->SetTextureStageState(i,D3DTSS_BUMPENVMAT00,0);
        manager_->SetTextureStageState(i,D3DTSS_BUMPENVMAT01,0);
        manager_->SetTextureStageState(i,D3DTSS_BUMPENVMAT10,0);
        manager_->SetTextureStageState(i,D3DTSS_BUMPENVMAT11,0);
        manager_->SetTextureStageState(i,D3DTSS_TEXCOORDINDEX,i);
        manager_->SetTextureStageState(i,D3DTSS_BUMPENVLSCALE,0);
        manager_->SetTextureStageState(i,D3DTSS_BUMPENVLOFFSET,0);
        manager_->SetTextureStageState(i,D3DTSS_TEXTURETRANSFORMFLAGS,0);
        manager_->SetTextureStageState(i,D3DTSS_COLORARG0,1);
        manager_->SetTextureStageState(i,D3DTSS_ALPHAARG0,1);
        manager_->SetTextureStageState(i,D3DTSS_RESULTARG,1);
        manager_->SetTextureStageState(i,D3DTSS_CONSTANT,0);
    }
    manager_->SetTextureStageState(0,D3DTSS_COLOROP,4);
    manager_->SetTextureStageState(0,D3DTSS_ALPHAOP,2);
}

// 0xb9d5e0, 0xb9d610, 0xb9d640
void PipelineStateD3D9::ClearTextures() {
    for (DWORD i=0; i<16; ++i) ClearTexture(i);
}
void PipelineStateD3D9::ClearTexture(DWORD i) { manager_->SetTexture(i,nullptr); }
void PipelineStateD3D9::Invalidate() { static_cast<StateManagerD3D9*>(manager_)->Invalidate(); }

// 0xb9d940 and 0xb9d980. Two false channels select all four components.
void PipelineStateD3D9::SetWireframe(bool enable) {
    manager_->SetRenderState(D3DRS_FILLMODE,enable ? D3DFILL_WIREFRAME : D3DFILL_SOLID);
}
void PipelineStateD3D9::SetColorWrite(bool color, bool alpha) {
    colorMask_ = color == alpha ? 15 : (color ? 7 : 8);
    manager_->SetRenderState(D3DRS_COLORWRITEENABLE,colorMask_);
}

// 0xb9d900, 0xbaa6b0
void PipelineStateD3D9::SetFog(bool enable,const D3DMATRIX* projection,float start,float end,D3DCOLOR color) {
    if (!enable) {
        manager_->SetRenderState(D3DRS_FOGENABLE,FALSE);
        D3DMATRIX identity{};
        identity._11=identity._22=identity._33=identity._44=1.0f;
        manager_->SetTransform(D3DTS_PROJECTION,&identity);
        return;
    }
    manager_->SetTransform(D3DTS_PROJECTION,projection);
    manager_->SetRenderState(D3DRS_FOGENABLE,TRUE);
    manager_->SetRenderState(D3DRS_RANGEFOGENABLE,TRUE);
    manager_->SetRenderState(D3DRS_FOGCOLOR,color);
    manager_->SetRenderState(D3DRS_FOGTABLEMODE,D3DFOG_LINEAR);
    manager_->SetRenderState(D3DRS_FOGSTART,FloatBits(LoadX87(start)));
    manager_->SetRenderState(D3DRS_FOGEND,FloatBits(LoadX87(end)));
}

// 0xb9d9e0, 0xbaa840. A mask-only change is valid without plane data.
void PipelineStateD3D9::SetClipPlane(DWORD index,bool enable,const D3DXVECTOR3* point,
                                     const D3DXVECTOR3* normal,const D3DXMATRIX* transform) {
    if (point && normal) {
        auto plane=clip9::Plane(*point,*normal);
        if (transform) plane=clip9::Transform(plane,*transform);
        static_cast<StateManagerD3D9*>(manager_)->SetClipPlane(index,&plane.a);
    }
    DWORD bit=1u<<(index&31);
    clipMask_=enable ? clipMask_|bit : clipMask_&~bit;
    manager_->SetRenderState(D3DRS_CLIPPLANEENABLE,clipMask_);
}

// 0xb9dae0, 0xbaa930
void PipelineStateD3D9::BeforeTechnique() {
    manager_->SetRenderState(D3DRS_COLORWRITEENABLE,colorMask_);
    manager_->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
    manager_->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
    manager_->SetRenderState(D3DRS_STENCILENABLE,FALSE);
    manager_->SetRenderState(D3DRS_ZENABLE,D3DZB_TRUE);
    manager_->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
    manager_->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
    manager_->SetRenderState(D3DRS_DEPTHBIAS,0);
    manager_->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
}

} // namespace gpg::gal
