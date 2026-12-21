#include "gpg/EffectD3D.h"
#include "gpg/RenderTargets.h"
#include "gpg/TextureD3D.h"
#include <type_traits>
#include <windows.h>
#include <d3dx9.h>
#include <d3d10.h>

namespace gpg::gal {

// 0xba4770, 0xba47f0, 0xba4da0
EffectD3D9::EffectD3D9(const EffectContext& c, ID3DXEffect* e, const std::shared_ptr<EffectDeviceHooks>& hooks)
    : Effect(c), effect_(e), hooks_(hooks) {}
EffectD3D9::~EffectD3D9() { Reset(); }
void EffectD3D9::Reset() {
    if (effect_) effect_->Release();
    effect_ = nullptr;
    context_ = {};
}

// 0xba4c10, 0xba4cc0. Keep the state manager owner alive through both calls.
void EffectD3D9::OnResetDevice() {
    if (!effect_) return;
    auto hooks = hooks_.lock();
    effect_->SetStateManager(hooks ? hooks->StateManager9() : nullptr);
    effect_->OnResetDevice();
}
void EffectD3D9::OnLostDevice() { if (effect_) effect_->OnLostDevice(); }

// 0xba4e30, 0xba4ef0, 0xba4f90, 0xba4fd0
EffectPoolD3D9::EffectPoolD3D9(const char* name, ID3DXEffectPool* p,
                             const std::shared_ptr<EffectDeviceHooks>& hooks)
    : EffectPool(name), pool_(p), hooks_(hooks) {}
EffectPoolD3D9::~EffectPoolD3D9() { Reset(); }
void EffectPoolD3D9::Reset() {
    if (pool_) pool_->Release();
    pool_ = nullptr;
}
void EffectPoolD3D9::Reset(const char* name, ID3DXEffectPool* p) {
    Reset();
    name_ = name;
    pool_ = p;
}

class EffectTechniqueD3D9 final : public EffectTechnique {
    std::weak_ptr<EffectD3D9> owner_;
    std::weak_ptr<EffectDeviceHooks> hooks_;
    D3DXHANDLE technique_;

    // The x86 weak lock returns empty after destruction. The original
    // dereferences it immediately. Leave detached children inert on x64.
    template<class Read>
    bool Annotation(const std::string& name, Read read) {
        auto owner = owner_.lock();                                         // 0xba6af0
        if (!owner || !owner->Native()) return false;
        auto* e = owner->Native();
        D3DXHANDLE h = e->GetAnnotationByName(technique_,name.c_str());
        if (!h) return false;
        read(e,h);
        return true;
    }
public:
    EffectTechniqueD3D9(const char* name, const std::shared_ptr<EffectD3D9>& owner,
                        const std::weak_ptr<EffectDeviceHooks>& hooks, D3DXHANDLE t)
        : EffectTechnique(name), owner_(owner), hooks_(hooks), technique_(t) {} // 0xba6200
    ~EffectTechniqueD3D9() override = default;                              // 0xba62e0

    uint32_t Begin() override {                                            // 0xba6370
        auto owner = owner_.lock();
        if (!owner || !owner->Native()) {
            active_ = false;
            return 0;
        }
        auto* e = owner->Native();
        e->SetTechnique(technique_);
        if (auto h = hooks_.lock()) h->BeforeTechnique();
        UINT passes = 0;
        e->Begin(&passes,D3DXFX_DONOTSAVESTATE);
        active_ = true;
        return passes;
    }
    void End() override {                                                  // 0xba6440
        auto owner = owner_.lock();
        if (owner && owner->Native()) {
            owner->Native()->End();
            if (auto h = hooks_.lock()) h->AfterTechnique();
        }
        active_ = false;
    }
    void BeginPass(uint32_t i) override {                                   // 0xba64f0
        if (auto e = owner_.lock(); e && e->Native()) e->Native()->BeginPass(i);
    }
    void EndPass() override {                                              // 0xba6590
        if (auto e = owner_.lock(); e && e->Native()) e->Native()->EndPass();
    }
    void CommitChanges() override { (void)owner_.lock(); }                   // 0xba6620

    bool GetAnnotation(bool& out, const std::string& name) override {       // 0xba6670
        return Annotation(name,[&](ID3DXEffect* e,D3DXHANDLE h){
            BOOL b = 0;
            e->GetBool(h,&b);
            out = b == 1;
        });
    }
    bool GetAnnotation(int& out, const std::string& name) override {        // 0xba6790
        return Annotation(name,[&](ID3DXEffect* e,D3DXHANDLE h){ e->GetInt(h,&out); });
    }
    bool GetAnnotation(float& out, const std::string& name) override {      // 0xba68a0
        return Annotation(name,[&](ID3DXEffect* e,D3DXHANDLE h){ e->GetFloat(h,&out); });
    }
    bool GetAnnotation(std::string& out, const std::string& name) override { // 0xba69b0
        return Annotation(name,[&](ID3DXEffect* e,D3DXHANDLE h){
            const char* value = nullptr;
            e->GetString(h,&value);
            if (value) out = value;
        });
    }
};

// 0xba4880. Append to the caller's list and stop at a null handle or failure.
void EffectD3D9::GetTechniques(Techniques& out) {
    if (!effect_) return;
    D3DXHANDLE t = nullptr;
    while (SUCCEEDED(effect_->FindNextValidTechnique(t,&t)) && t) {
        D3DXTECHNIQUE_DESC d{};
        effect_->GetTechniqueDesc(t,&d);
        out.push_back(std::make_shared<EffectTechniqueD3D9>(d.Name,shared_from_this(),hooks_,t));
    }
}

// 0xba4b50. The object keeps the requested name even on the fallback path.
std::shared_ptr<EffectTechnique> EffectD3D9::GetTechnique(const char* name) {
    if (!effect_) return {};
    auto handle = effect_->GetTechniqueByName(name);
    if (!handle) handle = effect_->GetTechniqueByName("test");              // 0x137eac0
    return std::make_shared<EffectTechniqueD3D9>(name,shared_from_this(),hooks_,handle);
}

// 0xbb61b0, 0xbb6230, 0xbb6580
EffectD3D10::EffectD3D10(const EffectContext& c, ID3D10Effect* e, const std::shared_ptr<EffectDeviceHooks>& hooks)
    : Effect(c), effect_(e), hooks_(hooks) {}
EffectD3D10::~EffectD3D10() { Reset(); }
void EffectD3D10::Reset() {
    if (effect_) effect_->Release();
    effect_ = nullptr;
    context_ = {};
}

// 0xbb6a60..0xbb6c10 and 0xbb7080..0xbb7230 share the four getter sequences.
template<class T, class V>
static bool ReadAnnotation10(T* target, V& out, const std::string& name) {
    if (!target) return false;
    auto* a = target->GetAnnotationByName(name.c_str());
    if (!a || !a->IsValid()) return false;
    if constexpr (std::is_same_v<V,bool>) {
        BOOL b = 0;
        a->AsScalar()->GetBool(&b);
        out = b == 1;
    } else if constexpr (std::is_same_v<V,int>) {
        a->AsScalar()->GetInt(&out);
    } else if constexpr (std::is_same_v<V,float>) {
        a->AsScalar()->GetFloat(&out);
    } else {
        const char* value = nullptr;
        a->AsString()->GetString(&value);
        if (value) out = value;
    }
    return true;
}

class EffectTechniqueD3D10 final : public EffectTechnique {
    ID3D10Effect* effect_;
    ID3D10EffectTechnique* technique_;
    std::weak_ptr<EffectDeviceHooks> hooks_;
public:
    EffectTechniqueD3D10(const char* name, ID3D10Effect* e, ID3D10EffectTechnique* t,
                         const std::weak_ptr<EffectDeviceHooks>& hooks)
        : EffectTechnique(name), effect_(e), technique_(t), hooks_(hooks) {
        if (effect_) effect_->AddRef();                                    // 0xbb68a0
    }
    ~EffectTechniqueD3D10() override { if (effect_) effect_->Release(); }   // 0xbb6930

    uint32_t Begin() override {                                            // 0xbb69c0
        if (!technique_) return 0;
        if (auto h = hooks_.lock()) h->BeforeTechnique();
        D3D10_TECHNIQUE_DESC d{};
        technique_->GetDesc(&d);
        active_ = true;
        return d.Passes;
    }
    void End() override {                                                  // 0xbb6a00
        if (!technique_) return;
        if (auto h = hooks_.lock()) h->AfterTechnique();
        active_ = false;
    }
    void BeginPass(uint32_t i) override {                                   // 0xbb6a20
        if (technique_) {
            if (auto* pass = technique_->GetPassByIndex(i)) pass->Apply(0);
        }
    }
    void EndPass() override {}                                             // 0xbb6a40
    void CommitChanges() override {}                                       // 0xbb6a50

    bool GetAnnotation(bool& b, const std::string& k) override { return ReadAnnotation10(technique_,b,k); }
    bool GetAnnotation(int& i, const std::string& k) override { return ReadAnnotation10(technique_,i,k); }
    bool GetAnnotation(float& f, const std::string& k) override { return ReadAnnotation10(technique_,f,k); }
    bool GetAnnotation(std::string& s, const std::string& k) override { return ReadAnnotation10(technique_,s,k); }
};

// 0xbb62a0
void EffectD3D10::GetTechniques(Techniques& out) {
    if (!effect_) return;
    D3D10_EFFECT_DESC d{};
    effect_->GetDesc(&d);
    for (UINT i = 0; i < d.Techniques; ++i) {
        auto* t = effect_->GetTechniqueByIndex(i);
        if (!t || !t->IsValid()) continue;
        D3D10_TECHNIQUE_DESC desc{};
        t->GetDesc(&desc);
        out.push_back(std::make_shared<EffectTechniqueD3D10>(desc.Name,effect_,t,hooks_));
    }
}

// 0xbb6480
std::shared_ptr<EffectTechnique> EffectD3D10::GetTechnique(const char* name) {
    if (!effect_) return {};
    auto* t = effect_->GetTechniqueByName(name);
    return std::make_shared<EffectTechniqueD3D10>(name,effect_,t,hooks_);
}

class EffectVariableD3D10 final : public EffectVariable {
    ID3D10Effect* effect_;
    ID3D10EffectVariable* variable_;
public:
    EffectVariableD3D10(const char* name, ID3D10Effect* e, ID3D10EffectVariable* v)
        : EffectVariable(name), effect_(e), variable_(v) {
        if (effect_) effect_->AddRef();                                    // 0xbb6c60
    }
    ~EffectVariableD3D10() override { if (effect_) effect_->Release(); }    // 0xbb6cf0

    uint32_t Bytes() override { return 0; }                                // 0xbb6d80
    void SetBool(bool b) override { if (variable_) variable_->AsScalar()->SetBool(b); }    // 0xbb6d90
    void SetInt(int i) override { if (variable_) variable_->AsScalar()->SetInt(i); }       // 0xbb6dc0
    void SetFloat(float f) override { if (variable_) variable_->AsScalar()->SetFloat(f); } // 0xbb6de0
    void SetVector(const float* v) override {                               // 0xbb6e00
        if (variable_) variable_->AsVector()->SetFloatVector(const_cast<float*>(v));
    }
    void SetFloatArray(uint32_t n, const float* v) override {               // 0xbb6e50
        SetValue(v,n*4u);
    }
    void SetValue(const void* v, uint32_t n) override {                     // 0xbb6e70
        if (variable_) variable_->SetRawValue(const_cast<void*>(v),0,n);
    }
    void SetMatrix(const float* m) override {                               // 0xbb6e90
        if (variable_) variable_->AsMatrix()->SetMatrix(const_cast<float*>(m));
    }

    // 0xbb6e20, 0xbb6eb0 use LEA on the pointer argument's stack slot.
    // The native calls supply the array itself so the driver cannot read
    // adjacent stack storage. Preserve the original raw fallback byte count.
    void SetVectorArray(uint32_t n, const float* v) override {
        if (variable_) variable_->AsVector()->SetFloatVectorArray(const_cast<float*>(v),0,n);
    }
    void SetMatrixArray(uint32_t n, const float* m) override {
        if (variable_ && FAILED(variable_->AsMatrix()->SetMatrixArray(const_cast<float*>(m),0,n))) SetValue(m,n*4u);
    }

    void SetTexture(std::shared_ptr<Texture> t) override {                  // 0xbb6f00
        if (!variable_) return;
        auto* resource = variable_->AsShaderResource();
        resource->SetResource(t ? static_cast<TextureD3D10*>(t.get())->View() : nullptr);
    }
    void SetRenderTarget(std::shared_ptr<RenderTarget> t) override {        // 0xbb6fa0
        if (!variable_) return;
        auto* resource = variable_->AsShaderResource();
        resource->SetResource(t ? static_cast<RenderTargetD3D10*>(t.get())->View() : nullptr);
    }
    void SetCubeRenderTarget(std::shared_ptr<CubeRenderTarget>) override {} // 0xbb7040

    bool GetAnnotation(bool& b, const std::string& k) override { return ReadAnnotation10(variable_,b,k); }
    bool GetAnnotation(int& i, const std::string& k) override { return ReadAnnotation10(variable_,i,k); }
    bool GetAnnotation(float& f, const std::string& k) override { return ReadAnnotation10(variable_,f,k); }
    bool GetAnnotation(std::string& s, const std::string& k) override { return ReadAnnotation10(variable_,s,k); }
};

// 0xbb63e0
std::shared_ptr<EffectVariable> EffectD3D10::GetVariable(const char* name) {
    if (!effect_) return {};
    auto* v = effect_->GetVariableByName(name);
    return std::make_shared<EffectVariableD3D10>(name,effect_,v);
}

} // namespace gpg::gal
