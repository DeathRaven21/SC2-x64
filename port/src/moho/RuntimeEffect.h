#pragma once
#include "EffectManager.h"
#include "EffectVisibility.h"
#include "EffectVectors.h"
#include "EntityRecords.h"
#include "EmitterCurve.h"
#include "WorldParticle.h"
#include <array>

namespace Moho {
class LuaMetatableFactory;
class RTrailBlueprint;
LuaMetatableFactory& EffectPrototype();                                       // 0x1577d1c
void RegisterRuntimeEffects();

// The x86 effect base keeps parameters, texture references, a placement
// matrix and the source link together. Beam and emitter slot meanings differ.
class CEffectImpl : public CEffectInstance {
public:
    CEffectImpl(CEffectManagerImpl&,int army,bool script);
    ~CEffectImpl() override;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<IEffect>(); } // 0x735cb0
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void SetTexture(unsigned,const char*);                                    // 0x735ef0
    void SetParameter(unsigned,float) override;                              // 0x7360c0
    void SetParameters(unsigned,const float*,unsigned) override;               // 0x736130
    float Parameter(unsigned) const override;
    gpg::Vector3 Vector(unsigned) const;
    Vector4f Color(unsigned) const;
    void Destroy();
    void Attach(Entity&) override;
    void Attach(Entity&,int) override;
    void Place(Entity&) override;
    void Place(Entity&,int) override;
    void Place(const gpg::Vector3&,const gpg::Vector3&) override;
    bool Sample(gpg::Matrix4&,float fraction,int history) const;              // 0x73aa10
    virtual SEfxCurve* Curve(unsigned) { return nullptr; }                     // 0x736180

    CEffectManagerImpl& Owner() const;
    IEffectManager* mOwner;                                                    // +0x3c
    int mArmy;
    EffectParameters mParameters;                                             // +0x48
    EffectTextures mTextures;                                                 // +0xc0
    gpg::Matrix4 mMatrix;
    SEntAttachInfo mSource;                                                    // +0x120
    bool mAttached=false;
protected:
    CEffectImpl();                                                             // 0x73a480, 0x73a620
    virtual void Changed() {}                                                 // 0x735ec0
    virtual void Placed() {}                                                  // 0x735ee0
};

enum class EmitterType : int {};

class CEfxEmitter final : public CEffectImpl {
public:
    CEfxEmitter();                                                           // 0x73d1e0
    CEfxEmitter(CEffectManagerImpl&,const gpg::Vector3&,REmitterBlueprint*,int,bool);
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CEfxEmitter>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    SEfxCurve* Curve(unsigned i) override { return i<mCurves.size() ? &mCurves[i]:nullptr; }
    void Update() override;
    void SetCurve(unsigned index,const SEfxCurve& value);
    void Changed() override { mPrepared=false; }                              // 0x73db50, 0x73db60
    void Placed() override;
    std::array<SEfxCurve,27> mCurves;
    REmitterBlueprint* mBlueprint=nullptr;
    int mPending=0;
    gpg::Vector3 mPosition{};
    bool mPrepared=false;
    EffectVisibility mVisibility;                                            // +0x704, +0x719
    float mEmission=0;                                                        // +0x664
    SWorldParticle mParticle;                                                 // +0x66c
    unsigned mCurveMask=0;                                                    // +0x6fc
    int mHistoryLimit=0;                                                      // +0x700
    EmitterType mType{};                                                      // +0x714
    bool Visible(const draw::Camera&);
    bool CanEmit();
    bool Expired();
    void SnapToWaterline(gpg::Vector3&) const;
    void Prepare(CMersenneTwister&);
    void Emit(int history,CMersenneTwister&);
};

class CEfxTrailEmitter final : public CEffectImpl {
public:
    CEfxTrailEmitter()=default;                                               // 0x756b70
    CEfxTrailEmitter(CEffectManagerImpl&,gpg::Vector3,RTrailBlueprint&,int,bool);
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CEfxTrailEmitter>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void Update() override;
    void Changed() override {}                                                // 0x756d40
    RTrailBlueprint* mBlueprint=nullptr;                                      // +0x150
    int mPending=0;
    float mAge=0,mTime=0,mDistance=0;
    gpg::Vector3 mDirection{};
    bool mHasDirection=false;
    EffectVisibility mVisibility;                                            // +0x164, +0x175
    bool Visible(const draw::Camera&);
    bool CanEmit();
private:
    bool Expired() const;
    void Emit(int history);
};

class CEfxBeam final : public CEffectImpl {
    CEfxBeam(CEffectManagerImpl&,int);
public:
    CEfxBeam();                                                              // 0x736190
    CEfxBeam(CEffectManagerImpl&,const BeamParameters&);
    CEfxBeam(CEffectManagerImpl&,RBeamBlueprint*,int);
    void Update() override;
    void Refresh();                                                           // 0x736730
    bool UpdateEndpoints();
    int mBlend=0;
    SEntAttachInfo mTarget;                                                    // +0x158
    SWorldBeam mBeam;
    bool mRefresh=true;
    EffectVisibility mVisibility;                                            // +0x154, +0x250
    bool Visible(const draw::Camera&);
};
} // namespace Moho
