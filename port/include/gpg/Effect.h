#pragma once
#include "EffectContext.h"

namespace gpg::gal {

class Texture;
class RenderTarget;
class CubeRenderTarget;

class EffectTechnique {
protected:
    std::string name_;
    bool active_ = false;
    explicit EffectTechnique(const char* name) : name_(name) {}
public:
    EffectTechnique(const EffectTechnique&) = delete;
    EffectTechnique& operator=(const EffectTechnique&) = delete;
    virtual ~EffectTechnique() = default;                                  // 0xba6190
    const std::string& GetName() const { return name_; }                    // 0xba6360, 0xbb69b0
    bool Active() const { return active_; }
    virtual uint32_t Begin() = 0;
    virtual void End() = 0;
    virtual void BeginPass(uint32_t index) = 0;
    virtual void EndPass() = 0;
    virtual void CommitChanges() = 0;
    virtual bool GetAnnotation(bool&, const std::string&) = 0;
    virtual bool GetAnnotation(int&, const std::string&) = 0;
    virtual bool GetAnnotation(float&, const std::string&) = 0;
    virtual bool GetAnnotation(std::string&, const std::string&) = 0;
};

class EffectVariable {
    uint8_t flag_ = 0;
    std::string name_;
protected:
    explicit EffectVariable(const char* name) : name_(name) {}
public:
    EffectVariable(const EffectVariable&) = delete;
    EffectVariable& operator=(const EffectVariable&) = delete;
    virtual ~EffectVariable() = default;                                    // 0xba6b80
    const std::string& GetName() const { return name_; }                    // 0xba6e80, 0xbb6d70
    virtual uint32_t Bytes() = 0;
    virtual void SetCubeRenderTarget(std::shared_ptr<CubeRenderTarget>) = 0;
    virtual void SetRenderTarget(std::shared_ptr<RenderTarget>) = 0;
    virtual void SetTexture(std::shared_ptr<Texture>) = 0;
    virtual void SetMatrix(const float*) = 0;
    virtual void SetFloatArray(uint32_t count, const float*) = 0;
    virtual void SetVector(const float*) = 0;
    virtual void SetValue(const void*, uint32_t bytes) = 0;
    virtual void SetFloat(float) = 0;
    virtual void SetInt(int) = 0;
    virtual void SetBool(bool) = 0;
    virtual void SetMatrixArray(uint32_t count, const float*) = 0;
    virtual void SetVectorArray(uint32_t count, const float*) = 0;
    virtual bool GetAnnotation(bool&, const std::string&) = 0;
    virtual bool GetAnnotation(int&, const std::string&) = 0;
    virtual bool GetAnnotation(float&, const std::string&) = 0;
    virtual bool GetAnnotation(std::string&, const std::string&) = 0;
    void SetFlag(uint8_t value) { flag_ = value; }                          // 0xba6b90
    uint8_t Flag() const { return flag_; }
};

class EffectPool {
protected:
    std::string name_;
    explicit EffectPool(const char* name) : name_(name) {}
public:
    EffectPool(const EffectPool&) = delete;
    EffectPool& operator=(const EffectPool&) = delete;
    virtual ~EffectPool() = default;                                        // 0xba4660
    const std::string& GetName() const { return name_; }
    virtual std::shared_ptr<EffectVariable> GetVariable(const char*) = 0;
};

class Effect {
protected:
    EffectContext context_;

    // Both backends retain the source metadata and macros, dropping the
    // reference to the original byte buffer after the driver consumes it.
    Effect() = default;
    explicit Effect(const EffectContext& c) : context_(c) { context_.bytes = {}; }
public:
    using Techniques = std::vector<std::shared_ptr<EffectTechnique>>;
    Effect(const Effect&) = delete;
    Effect& operator=(const Effect&) = delete;
    virtual ~Effect() = default;                                            // 0xba4640
    const EffectContext& GetContext() const { return context_; }             // 0xba4870, 0xbb6290
    virtual void GetTechniques(Techniques&) = 0;
    virtual std::shared_ptr<EffectVariable> GetVariable(const char*) = 0;
    virtual std::shared_ptr<EffectTechnique> GetTechnique(const char*) = 0;
    virtual void OnResetDevice() = 0;
    virtual void OnLostDevice() = 0;
};

} // namespace gpg::gal
