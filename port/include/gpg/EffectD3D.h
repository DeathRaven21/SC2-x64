#pragma once
#include "Effect.h"

struct ID3DXEffect;
struct ID3DXEffectPool;
struct ID3DXEffectStateManager;
struct ID3D10Effect;

namespace gpg::gal {

// The device owns these callbacks. Effects and techniques borrow them
// through weak references so a device can also retain effects.
struct EffectDeviceHooks {
    virtual ~EffectDeviceHooks() = default;
    virtual void BeforeTechnique() = 0;                                    // Device +0xec
    virtual void AfterTechnique() = 0;                                     // Device +0xf0
    virtual void BeforeTexture() = 0;                                      // Device +0x10
    virtual ID3DXEffectStateManager* StateManager9() = 0;                   // Device +0x20
};

// Constructors adopt the caller's COM reference. Create D3D9 wrappers
// under shared ownership so their child objects can lock a weak reference.
class EffectD3D9 final : public Effect, public std::enable_shared_from_this<EffectD3D9> {
    ID3DXEffect* effect_ = nullptr;
    std::weak_ptr<EffectDeviceHooks> hooks_;
public:
    EffectD3D9() = default;                                                 // 0xba46f0
    EffectD3D9(const EffectContext&, ID3DXEffect*, const std::shared_ptr<EffectDeviceHooks>& = {});
    ~EffectD3D9() override;
    ID3DXEffect* Native() const { return effect_; }                         // 0xba4e20
    void Reset();
    void GetTechniques(Techniques&) override;
    std::shared_ptr<EffectVariable> GetVariable(const char*) override;
    std::shared_ptr<EffectTechnique> GetTechnique(const char*) override;
    void OnResetDevice() override;
    void OnLostDevice() override;
};

class EffectPoolD3D9 final : public EffectPool, public std::enable_shared_from_this<EffectPoolD3D9> {
    ID3DXEffectPool* pool_;
    std::weak_ptr<EffectDeviceHooks> hooks_;
public:
    EffectPoolD3D9(const char*, ID3DXEffectPool*, const std::shared_ptr<EffectDeviceHooks>& = {});
    ~EffectPoolD3D9() override;
    ID3DXEffectPool* Native() const { return pool_; }                       // 0xba50d0
    void Reset();
    void Reset(const char*, ID3DXEffectPool*);
    std::shared_ptr<EffectVariable> GetVariable(const char*) override;
};

class EffectD3D10 final : public Effect {
    ID3D10Effect* effect_ = nullptr;
    std::weak_ptr<EffectDeviceHooks> hooks_;
public:
    EffectD3D10() = default;                                                // 0xbb6140
    EffectD3D10(const EffectContext&, ID3D10Effect*, const std::shared_ptr<EffectDeviceHooks>& = {});
    ~EffectD3D10() override;
    ID3D10Effect* Native() const { return effect_; }
    void Reset();
    void GetTechniques(Techniques&) override;
    std::shared_ptr<EffectVariable> GetVariable(const char*) override;
    std::shared_ptr<EffectTechnique> GetTechnique(const char*) override;
    void OnResetDevice() override {}                                        // 0xbb6520
    void OnLostDevice() override {}                                         // 0xbb6530
};

} // namespace gpg::gal
