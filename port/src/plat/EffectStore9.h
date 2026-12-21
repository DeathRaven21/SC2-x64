#pragma once
#include "gpg/EffectD3D.h"
#include <windows.h>
#include <d3dx9.h>

namespace gpg::gal {

class VariableStore {
public:
    virtual ~VariableStore() = default;                                      // 0xba6bb0
    virtual void SetBool(D3DXHANDLE,BOOL) = 0;
    virtual void SetInt(D3DXHANDLE,int) = 0;
    virtual void SetFloat(D3DXHANDLE,float) = 0;
    virtual void SetVector(D3DXHANDLE,const D3DXVECTOR4*) = 0;
    virtual void SetVectorArray(D3DXHANDLE,const D3DXVECTOR4*,UINT) = 0;
    virtual void SetFloatArray(D3DXHANDLE,const float*,UINT) = 0;
    virtual void SetValue(D3DXHANDLE,const void*,UINT) = 0;
    virtual void SetMatrix(D3DXHANDLE,const D3DXMATRIX*) = 0;
    virtual void SetMatrixArray(D3DXHANDLE,const D3DXMATRIX*,UINT) = 0;
    virtual void SetTexture(D3DXHANDLE,IDirect3DBaseTexture9*) = 0;
    virtual UINT Bytes(D3DXHANDLE) = 0;
    virtual BOOL GetBool(D3DXHANDLE) = 0;
    virtual int GetInt(D3DXHANDLE) = 0;
    virtual float GetFloat(D3DXHANDLE) = 0;
    virtual void GetValue(D3DXHANDLE,void*) = 0;
    virtual void GetDesc(D3DXHANDLE,D3DXPARAMETER_DESC*) = 0;
    virtual D3DXHANDLE Annotation(D3DXHANDLE,const char*) = 0;
};

// Pooled variables in this build retain only a weak reference. The setters
// acquire and release it without writing to an effect. Texture, value and
// descriptor accessors and annotation lookup skip even that step.
class PoolVariableStore final : public VariableStore {
    std::weak_ptr<EffectPoolD3D9> owner_;
    void Touch() const { (void)owner_.lock(); }                             // 0xba8650
public:
    explicit PoolVariableStore(const std::shared_ptr<EffectPoolD3D9>& owner) : owner_(owner) {} // 0xba8110
    ~PoolVariableStore() override = default;                               // 0xba81a0
    void SetBool(D3DXHANDLE,BOOL) override { Touch(); }                      // 0xba8200
    void SetInt(D3DXHANDLE,int) override { Touch(); }                        // 0xba8250
    void SetFloat(D3DXHANDLE,float) override { Touch(); }                    // 0xba82a0
    void SetVector(D3DXHANDLE,const D3DXVECTOR4*) override { Touch(); }      // 0xba82f0
    void SetVectorArray(D3DXHANDLE,const D3DXVECTOR4*,UINT) override { Touch(); } // 0xba8340
    void SetFloatArray(D3DXHANDLE,const float*,UINT) override { Touch(); }   // 0xba8390
    void SetTexture(D3DXHANDLE,IDirect3DBaseTexture9*) override {}           // 0xba83e0
    void SetValue(D3DXHANDLE,const void*,UINT) override { Touch(); }         // 0xba83f0
    void SetMatrix(D3DXHANDLE,const D3DXMATRIX*) override { Touch(); }       // 0xba8440
    void SetMatrixArray(D3DXHANDLE,const D3DXMATRIX*,UINT) override { Touch(); } // 0xba8490
    UINT Bytes(D3DXHANDLE) override { Touch(); return 0; }                   // 0xba84e0
    void GetValue(D3DXHANDLE,void*) override {}                             // 0xba8530
    D3DXHANDLE Annotation(D3DXHANDLE,const char*) override { return nullptr; } // 0xba8540
    BOOL GetBool(D3DXHANDLE) override { Touch(); return 0; }                 // 0xba8550
    int GetInt(D3DXHANDLE) override { Touch(); return 0; }                   // 0xba85a0
    float GetFloat(D3DXHANDLE) override { Touch(); return 0; }               // 0xba85f0
    void GetDesc(D3DXHANDLE,D3DXPARAMETER_DESC*) override {}                // 0xba8640
};

} // namespace gpg::gal
