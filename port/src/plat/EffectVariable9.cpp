#include "EffectStore9.h"
#include "gpg/RenderTargets.h"
#include "gpg/TextureD3D.h"

namespace gpg::gal {

class EffectVariableStore final : public VariableStore {
    std::weak_ptr<EffectD3D9> owner_;

    // 0xba6af0. Keep the effect alive for the duration of each driver call.
    template<auto Method, class... Args>
    auto Call(Args... args) {
        auto effect = owner_.lock();
        using Result = decltype((effect->Native()->*Method)(args...));
        if (!effect || !effect->Native()) return Result{};
        return (effect->Native()->*Method)(args...);
    }
public:
    explicit EffectVariableStore(const std::shared_ptr<EffectD3D9>& owner) : owner_(owner) {} // 0xba7560
    ~EffectVariableStore() override = default;                             // 0xba7600
    void SetBool(D3DXHANDLE h, BOOL b) override { Call<&ID3DXEffect::SetBool>(h,b); }   // 0xba7660
    void SetInt(D3DXHANDLE h, int i) override { Call<&ID3DXEffect::SetInt>(h,i); }      // 0xba7700
    void SetFloat(D3DXHANDLE h, float f) override { Call<&ID3DXEffect::SetFloat>(h,f); }// 0xba77a0
    void SetVector(D3DXHANDLE h, const D3DXVECTOR4* v) override {           // 0xba7840
        Call<&ID3DXEffect::SetVector>(h,v);
    }
    void SetVectorArray(D3DXHANDLE h, const D3DXVECTOR4* v, UINT n) override { // 0xba78e0
        Call<&ID3DXEffect::SetVectorArray>(h,v,n);
    }
    void SetFloatArray(D3DXHANDLE h, const float* v, UINT n) override {     // 0xba7980
        Call<&ID3DXEffect::SetFloatArray>(h,v,n);
    }
    void SetValue(D3DXHANDLE h, const void* p, UINT n) override {           // 0xba7a20
        Call<&ID3DXEffect::SetValue>(h,p,n);
    }
    void SetMatrix(D3DXHANDLE h, const D3DXMATRIX* m) override {            // 0xba7ac0
        Call<&ID3DXEffect::SetMatrix>(h,m);
    }
    void SetMatrixArray(D3DXHANDLE h, const D3DXMATRIX* m, UINT n) override { // 0xba7b60
        Call<&ID3DXEffect::SetMatrixArray>(h,m,n);
    }
    void SetTexture(D3DXHANDLE h, IDirect3DBaseTexture9* t) override {      // 0xba7c00
        Call<&ID3DXEffect::SetTexture>(h,t);
    }
    UINT Bytes(D3DXHANDLE h) override {                                    // 0xba7ca0
        D3DXPARAMETER_DESC d{};
        GetDesc(h,&d);
        return d.Bytes;
    }
    void GetValue(D3DXHANDLE h, void* out) override {                       // 0xba7d40
        Call<&ID3DXEffect::GetValue>(h,out,~0u);
    }
    D3DXHANDLE Annotation(D3DXHANDLE h, const char* key) override {         // 0xba7de0
        return Call<&ID3DXEffect::GetAnnotationByName>(h,key);
    }
    BOOL GetBool(D3DXHANDLE h) override {                                   // 0xba7e80
        BOOL b = 0;
        Call<&ID3DXEffect::GetBool>(h,&b);
        return b;
    }
    int GetInt(D3DXHANDLE h) override {                                     // 0xba7f20
        int i = 0;
        Call<&ID3DXEffect::GetInt>(h,&i);
        return i;
    }
    float GetFloat(D3DXHANDLE h) override {                                 // 0xba7fc0
        float f = 0;
        Call<&ID3DXEffect::GetFloat>(h,&f);
        return f;
    }
    void GetDesc(D3DXHANDLE h, D3DXPARAMETER_DESC* d) override {            // 0xba8070
        Call<&ID3DXEffect::GetParameterDesc>(h,d);
    }
};

class EffectVariableD3D9 final : public EffectVariable {
    std::unique_ptr<VariableStore> store_;
    D3DXHANDLE handle_;
    std::weak_ptr<EffectDeviceHooks> hooks_;
public:
    EffectVariableD3D9(const char* name, D3DXHANDLE h, const std::shared_ptr<EffectD3D9>& owner,
                       const std::weak_ptr<EffectDeviceHooks>& hooks)        // 0xba6c20, 0xba73c0
        : EffectVariable(name), store_(std::make_unique<EffectVariableStore>(owner)), handle_(h), hooks_(hooks) {}
    EffectVariableD3D9(const char* name, const std::shared_ptr<EffectPoolD3D9>& pool,
                       const std::weak_ptr<EffectDeviceHooks>& hooks)        // 0xba6d10, 0xba7490
        : EffectVariable(name), store_(std::make_unique<PoolVariableStore>(pool)), handle_(nullptr), hooks_(hooks) {}
    ~EffectVariableD3D9() override = default;                               // 0xba6e00

    uint32_t Bytes() override { return store_->Bytes(handle_); }             // 0xba6e90
    void SetBool(bool b) override { store_->SetBool(handle_,b); }            // 0xba6eb0
    void SetInt(int i) override { store_->SetInt(handle_,i); }               // 0xba6ed0
    void SetFloat(float f) override { store_->SetFloat(handle_,f); }         // 0xba6ef0
    void SetVector(const float* v) override {                              // 0xba6f10
        store_->SetVector(handle_,reinterpret_cast<const D3DXVECTOR4*>(v));
    }
    void SetVectorArray(uint32_t n, const float* v) override {              // 0xba6f30
        store_->SetVectorArray(handle_,reinterpret_cast<const D3DXVECTOR4*>(v),n);
    }
    void SetFloatArray(uint32_t n, const float* v) override {               // 0xba6f50
        store_->SetFloatArray(handle_,v,n);
    }
    void SetValue(const void* v, uint32_t n) override { store_->SetValue(handle_,v,n); } // 0xba6f70
    void SetMatrix(const float* m) override {                              // 0xba6f90
        store_->SetMatrix(handle_,reinterpret_cast<const D3DXMATRIX*>(m));
    }
    void SetMatrixArray(uint32_t n, const float* m) override {              // 0xba6fb0
        store_->SetMatrixArray(handle_,reinterpret_cast<const D3DXMATRIX*>(m),n);
    }

    void SetTexture(std::shared_ptr<Texture> t) override {                  // 0xba6fd0
        IDirect3DBaseTexture9* native = nullptr;
        if (t) {
            uint32_t type = t->GetContext().type;
            if (type >= 1 && type <= 3) {
                if (auto h = hooks_.lock()) h->BeforeTexture();
                if (t->GetContext().type == type) native = static_cast<TextureD3D9*>(t.get())->Native();
            }
        }
        store_->SetTexture(handle_,native);
    }
    void SetRenderTarget(std::shared_ptr<RenderTarget> t) override {        // 0xba7110
        store_->SetTexture(handle_,t ? static_cast<RenderTargetD3D9*>(t.get())->Native() : nullptr);
    }
    void SetCubeRenderTarget(std::shared_ptr<CubeRenderTarget> t) override { // 0xba71b0
        store_->SetTexture(handle_,t ? static_cast<CubeRenderTargetD3D9*>(t.get())->Native() : nullptr);
    }

    bool GetAnnotation(bool& out, const std::string& k) override {         // 0xba7250
        auto a = store_->Annotation(handle_,k.c_str());
        if (!a) return false;
        out = store_->GetBool(a) == 1;
        return true;
    }
    bool GetAnnotation(int& out, const std::string& k) override {          // 0xba72a0
        auto a = store_->Annotation(handle_,k.c_str());
        if (!a) return false;
        out = store_->GetInt(a);
        return true;
    }
    bool GetAnnotation(float& out, const std::string& k) override {        // 0xba72f0
        auto a = store_->Annotation(handle_,k.c_str());
        if (!a) return false;
        out = store_->GetFloat(a);
        return true;
    }
    bool GetAnnotation(std::string& out, const std::string& k) override {  // 0xba7340
        if (auto a = store_->Annotation(handle_,k.c_str())) {
            D3DXPARAMETER_DESC d{};
            store_->GetDesc(a,&d);
            const char* value = nullptr;
            store_->GetValue(a,&value);
            if (value) out = value;
        }
        return false; // The original clears AL on both exits, even after writing the string.
    }
};

// 0xba4a50, 0xba4ff0
std::shared_ptr<EffectVariable> EffectD3D9::GetVariable(const char* name) {
    if (!effect_) return {};
    auto h = effect_->GetParameterByName(nullptr,name);
    return std::make_shared<EffectVariableD3D9>(name,h,shared_from_this(),hooks_);
}
std::shared_ptr<EffectVariable> EffectPoolD3D9::GetVariable(const char* name) {
    return std::make_shared<EffectVariableD3D9>(name,shared_from_this(),hooks_);
}

} // namespace gpg::gal
