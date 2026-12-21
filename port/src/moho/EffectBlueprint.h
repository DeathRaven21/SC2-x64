#pragma once
#include "EmitterCurve.h"
#include "ResourceId.h"
#include "TransformReflect.h"

namespace Moho {
class RRuleGameRules;
class REmitterBlueprint;
class RTrailBlueprint;
class RBeamBlueprint;

class REffectBlueprint : public gpg::RObject {
public:
    virtual RTrailBlueprint* AsTrail() { return nullptr; }                     // 0x55bb50
    virtual RBeamBlueprint* AsBeam() { return nullptr; }                       // 0x55bb60
    virtual REmitterBlueprint* AsEmitter() { return nullptr; }                 // 0x55bb70
    virtual void Reset() {}                                                   // 0x55bb80

    RRuleGameRules* mSpec=nullptr;
    RResId mBlueprintId;
    bool mHighFidelity=true, mMedFidelity=true, mLowFidelity=true;
};

class REmitterBlueprint : public REffectBlueprint {
public:
    REmitterBlueprint() { Reset(); }
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REmitterBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    REmitterBlueprint* AsEmitter() override { return this; }
    void Reset() override;

    REmitterBlueprintCurve mSizeCurve;
    REmitterBlueprintCurve mXDirectionCurve;
    REmitterBlueprintCurve mYDirectionCurve;
    REmitterBlueprintCurve mZDirectionCurve;
    REmitterBlueprintCurve mEmitRateCurve;
    REmitterBlueprintCurve mLifetimeCurve;
    REmitterBlueprintCurve mVelocityCurve;
    REmitterBlueprintCurve mXAccelCurve;
    REmitterBlueprintCurve mYAccelCurve;
    REmitterBlueprintCurve mZAccelCurve;
    REmitterBlueprintCurve mResistanceCurve;
    REmitterBlueprintCurve mStartSizeCurve;
    REmitterBlueprintCurve mEndSizeCurve;
    REmitterBlueprintCurve mInitialRotationCurve;
    REmitterBlueprintCurve mRotationRateCurve;
    REmitterBlueprintCurve mFrameRateCurve;
    REmitterBlueprintCurve mTextureSelectionCurve;
    REmitterBlueprintCurve mXPosCurve;
    REmitterBlueprintCurve mYPosCurve;
    REmitterBlueprintCurve mZPosCurve;
    REmitterBlueprintCurve mRampSelectionCurve;
    REmitterBlueprintCurve mDistMapScaleCurve;
    REmitterBlueprintCurve mDistMapBeginStrengthCurve;
    REmitterBlueprintCurve mDistMapEndStrengthCurve;
    REmitterBlueprintCurve mDistMapUShiftRateCurve;
    REmitterBlueprintCurve mDistMapVShiftRateCurve;
    REmitterBlueprintCurve mDistMapRotationRateCurve;
    float mTextureStripcount;
    float mSortOrder;
    float mLODCutoff;
    float mLifetime;
    float mRepeattime;
    float mTextureFramecount;
    int mBlendmode;
    std::string mTexture;
    std::string mRampTexture;
    std::string mDistortionMapTexture;
    bool mLocalVelocity;
    bool mLocalAcceleration;
    bool mGravity;
    bool mAlignRotation;
    bool mAlignToBone;
    bool mEmitIfVisible;
    bool mCatchupEmit;
    bool mCreateIfVisible;
    bool mParticleResistance;
    bool mFlat;
    bool mInterpolateEmission;
    bool mSnapToWaterline;
    bool mOnlyEmitOnWater;
};

class RTrailBlueprint : public REffectBlueprint {
public:
    RTrailBlueprint() { Reset(); }
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RTrailBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    RTrailBlueprint* AsTrail() override { return this; }
    void Reset() override;

    float mLifetime;
    float mTrailLength;
    float mSize;
    float mSortOrder;
    int mBlendMode;
    float mLODCutoff;
    float mTextureRepeatRate;
    std::string mRepeatTexture;
    std::string mRampTexture;
    bool mEmitIfVisible;
    bool mCatchupEmit;
};

class RBeamBlueprint : public REffectBlueprint {
public:
    RBeamBlueprint() { Reset(); }
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RBeamBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    RBeamBlueprint* AsBeam() override { return this; }
    void Reset() override;

    float mLength;
    float mLifetime;
    float mThickness;
    float mUShift;
    float mVShift;
    std::string mTextureName;
    Vector4f mStartColor;
    Vector4f mEndColor;
    float mLODCutoff;
    float mRepeatRate;
    int mBlendmode;
};

void EFX_RegisterBlueprintReflection();
} // namespace Moho
