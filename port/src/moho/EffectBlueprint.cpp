#include "EffectBlueprint.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include <cstddef>

namespace Moho {
namespace {
// Preserve the declaration order before Finish sorts the fields. Emitter
// and trail explicitly register BlueprintId again at the inherited offset.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void DefineEffect(BlueprintType<REffectBlueprint>& type) { // 0x55cbb0
    using T=REffectBlueprint;
    type.Base<gpg::RObject>();
    type.Field<RResId>("BlueprintId",offsetof(T,mBlueprintId),"Blueprint ID");
    type.Field<bool>("HighFidelity",offsetof(T,mHighFidelity),"Allowed in high fidelity");
    type.Field<bool>("MedFidelity",offsetof(T,mMedFidelity),"Allowed in medium fidelity");
    type.Field<bool>("LowFidelity",offsetof(T,mLowFidelity),"Allowed in low fidelity");
}

void DefineEmitter(BlueprintType<REmitterBlueprint>& type) { // 0x55cfe0
    using T=REmitterBlueprint;
    type.Defaults();
    type.Base<REffectBlueprint>();
    type.Field<RResId>("BlueprintId",offsetof(T,mBlueprintId),"Blueprint ID");
    type.Field<REmitterBlueprintCurve>("SizeCurve",offsetof(T,mSizeCurve),"Size of emitter over time");
    type.Field<REmitterBlueprintCurve>("XDirectionCurve",offsetof(T,mXDirectionCurve),"X direction");
    type.Field<REmitterBlueprintCurve>("YDirectionCurve",offsetof(T,mYDirectionCurve),"Y direction");
    type.Field<REmitterBlueprintCurve>("ZDirectionCurve",offsetof(T,mZDirectionCurve),"Z direction");
    type.Field<REmitterBlueprintCurve>("EmitRateCurve",offsetof(T,mEmitRateCurve),"EmitRateCurve");
    type.Field<REmitterBlueprintCurve>("LifetimeCurve",offsetof(T,mLifetimeCurve),"LifetimeCurve");
    type.Field<REmitterBlueprintCurve>("VelocityCurve",offsetof(T,mVelocityCurve),"VelocityCurve");
    type.Field<REmitterBlueprintCurve>("XAccelCurve",offsetof(T,mXAccelCurve),"XAccelCurve");
    type.Field<REmitterBlueprintCurve>("YAccelCurve",offsetof(T,mYAccelCurve),"YAccelCurve");
    type.Field<REmitterBlueprintCurve>("ZAccelCurve",offsetof(T,mZAccelCurve),"ZAccelCurve");
    type.Field<REmitterBlueprintCurve>("ResistanceCurve",offsetof(T,mResistanceCurve),
        "drag coefficient (actually, the drag coefficient divied by the mass)");
    type.Field<REmitterBlueprintCurve>("StartSizeCurve",offsetof(T,mStartSizeCurve),"StartSizeCurve");
    type.Field<REmitterBlueprintCurve>("EndSizeCurve",offsetof(T,mEndSizeCurve),"EndSizeCurve");
    type.Field<REmitterBlueprintCurve>("InitialRotationCurve",offsetof(T,mInitialRotationCurve),
        "InitialRotationCurve");
    type.Field<REmitterBlueprintCurve>("RotationRateCurve",offsetof(T,mRotationRateCurve),"RotationRateCurve");
    type.Field<REmitterBlueprintCurve>("FrameRateCurve",offsetof(T,mFrameRateCurve),"FrameRateCurve");
    type.Field<REmitterBlueprintCurve>("TextureSelectionCurve",offsetof(T,mTextureSelectionCurve),
        "TextureSelectionCurve");
    type.Field<REmitterBlueprintCurve>("XPosCurve",offsetof(T,mXPosCurve),"X Offset Curve");
    type.Field<REmitterBlueprintCurve>("YPosCurve",offsetof(T,mYPosCurve),"Y Offset Curve");
    type.Field<REmitterBlueprintCurve>("ZPosCurve",offsetof(T,mZPosCurve),"Z Offset Curve");
    type.Field<REmitterBlueprintCurve>("RampSelectionCurve",offsetof(T,mRampSelectionCurve),
        "RampSelectionCurve");
    type.Field<REmitterBlueprintCurve>("DistMapScaleCurve",offsetof(T,mDistMapScaleCurve),
        "Texture repeat scale curve of the distortion map");
    type.Field<REmitterBlueprintCurve>("DistMapBeginStrengthCurve",offsetof(T,mDistMapBeginStrengthCurve),
        "Initial strength that the distortion map will modify UV's of a particle");
    type.Field<REmitterBlueprintCurve>("DistMapEndStrengthCurve",offsetof(T,mDistMapEndStrengthCurve),
        "Final strength that the distortion map will modify UV's of a particle");
    type.Field<REmitterBlueprintCurve>("DistMapUShiftRateCurve",offsetof(T,mDistMapUShiftRateCurve),
        "Rate at which we scroll U texture coordinates of the distortion map");
    type.Field<REmitterBlueprintCurve>("DistMapVShiftRateCurve",offsetof(T,mDistMapVShiftRateCurve),
        "Rate at which we scroll V texture coordinates of the distortion map");
    type.Field<REmitterBlueprintCurve>("DistMapRotationRateCurve",offsetof(T,mDistMapRotationRateCurve),
        "Rate at which we rotate texture coordinates around the center of the distortion map");
    type.Field<bool>("LocalVelocity",offsetof(T,mLocalVelocity),"Is velocity attached to bone");
    type.Field<bool>("LocalAcceleration",offsetof(T,mLocalAcceleration),"Is acceleration attached to bone");
    type.Field<bool>("Gravity",offsetof(T,mGravity),"Gravity enabled?");
    type.Field<bool>("AlignRotation",offsetof(T,mAlignRotation),
        "Align the rotation of the particle with direction?");
    type.Field<bool>("AlignToBone",offsetof(T,mAlignToBone),
        "Align the intitial rotation of the particle to the bone");
    type.Field<bool>("EmitIfVisible",offsetof(T,mEmitIfVisible),
        "Emit particles ONLY if this is emitter is visible");
    type.Field<bool>("ParticleResistance",offsetof(T,mParticleResistance),
        "true to enable the use of drag on a particle");
    type.Field<bool>("CatchupEmit",offsetof(T,mCatchupEmit),
        "catchup particles for the ticks that we weren't visible");
    type.Field<bool>("CreateIfVisible",offsetof(T,mCreateIfVisible),
        "when this emitter is initially created only create and emit if visible");
    type.Field<bool>("Flat",offsetof(T,mFlat),"Make the particles flat in world space.");
    type.Field<bool>("InterpolateEmission",offsetof(T,mInterpolateEmission),"Interpolate emission over tick");
    type.Field<bool>("SnapToWaterline",offsetof(T,mSnapToWaterline),
        "Snap underwater emission to the waterline");
    type.Field<bool>("OnlyEmitOnWater",offsetof(T,mOnlyEmitOnWater),"Only emit if over water");
    type.Field<float>("TextureStripcount",offsetof(T,mTextureStripcount),
        "Number of strips in the animated texture");
    type.Field<float>("SortOrder",offsetof(T,mSortOrder),"Sort order of particles emitted");
    type.Field<float>("Lifetime",offsetof(T,mLifetime),"Lifetime of emitter in ticks");
    type.Field<float>("LODCutoff",offsetof(T,mLODCutoff),"Distance emission cuts out.");
    type.Field<float>("Repeattime",offsetof(T,mRepeattime),"Repeattime of emitter in ticks");
    type.Field<float>("TextureFramecount",offsetof(T,mTextureFramecount),
        "number of frames in texture we are using.");
    type.Field<int>("Blendmode",offsetof(T,mBlendmode),"Blendmode for this emitter.");
    type.Field<std::string>("Texture",offsetof(T,mTexture),"Name of texture we are using for this particle");
    type.Field<std::string>("RampTexture",offsetof(T,mRampTexture),
        "Name of ramp texture we are using for this particle");
    type.Field<std::string>("DistortionMapTexture",offsetof(T,mDistortionMapTexture),
        "Name of distortion map texture we are using for this particle");
}

void DefineTrail(BlueprintType<RTrailBlueprint>& type) { // 0x55cd70
    using T=RTrailBlueprint;
    type.Defaults();
    type.Base<REffectBlueprint>();
    type.Field<RResId>("BlueprintId",offsetof(T,mBlueprintId),"Blueprint ID");
    type.Field<float>("Lifetime",offsetof(T,mLifetime),"Lifetime of emitter");
    type.Field<float>("TrailLength",offsetof(T,mTrailLength),"Trail Length");
    type.Field<float>("Size",offsetof(T,mSize),"Startsize");
    type.Field<float>("SortOrder",offsetof(T,mSortOrder),"Sort Order");
    type.Field<int>("BlendMode",offsetof(T,mBlendMode),"BlendMode");
    type.Field<float>("TextureRepeatRate",offsetof(T,mTextureRepeatRate),"Texture repeat rate in units");
    type.Field<float>("LODCutoff",offsetof(T,mLODCutoff),"cutoff distance");
    type.Field<bool>("EmitIfVisible",offsetof(T,mEmitIfVisible),
        "Emit particles ONLY if this is emitter is visible");
    type.Field<bool>("CatchupEmit",offsetof(T,mCatchupEmit),
        "catchup particles for the ticks that we weren't visible");
    type.Field<std::string>("RepeatTexture",offsetof(T,mRepeatTexture),"name of texture that repeats");
    type.Field<std::string>("RampTexture",offsetof(T,mRampTexture),"RampTextureName");
}

void DefineBeam(BlueprintType<RBeamBlueprint>& type) { // 0x55d660
    using T=RBeamBlueprint;
    type.Defaults();
    type.Base<REffectBlueprint>();
    type.Field<float>("Length",offsetof(T,mLength),"Total length of beam");
    type.Field<float>("Lifetime",offsetof(T,mLifetime),"Lifetime of the emitter");
    type.Field<float>("Thickness",offsetof(T,mThickness),"Thickness of the beam");
    type.Field<float>("LODCutoff",offsetof(T,mLODCutoff),"cutoff distance");
    type.Field<std::string>("TextureName",offsetof(T,mTextureName),"Filename of texture");
    type.Field<Vector4f>("StartColor",offsetof(T,mStartColor),"RGBA start color of beam");
    type.Field<Vector4f>("EndColor",offsetof(T,mEndColor),"RGBA end color of beam");
    type.Field<float>("UShift",offsetof(T,mUShift),"U Texture shift of beam texture");
    type.Field<float>("VShift",offsetof(T,mVShift),"V Texture shift of beam texture");
    type.Field<float>("RepeatRate",offsetof(T,mRepeatRate),"How often the texture repeats per ogrid");
    type.Field<int>("Blendmode",offsetof(T,mBlendmode),"blendmode of this beam");
}

#pragma clang diagnostic pop
} // namespace

void REmitterBlueprint::Reset() {                                             // 0x55c460
    mHighFidelity=mMedFidelity=mLowFidelity=true;
    mLocalVelocity=mLocalAcceleration=mGravity=mAlignRotation=mAlignToBone=false;
    mEmitIfVisible=mCatchupEmit=true;
    mCreateIfVisible=mParticleResistance=mFlat=false;
    mInterpolateEmission=true;
    mSnapToWaterline=mOnlyEmitOnWater=false;
    mTextureStripcount=1;
    mSortOrder=0;
    mLODCutoff=100;
    mLifetime=mRepeattime=0;
    mTextureFramecount=1;
    mBlendmode=0;
    mTexture.clear();
    mRampTexture.clear();
    mDistortionMapTexture.clear();
    for (auto* curve:{
        &mSizeCurve, &mXDirectionCurve, &mYDirectionCurve,
        &mZDirectionCurve, &mEmitRateCurve, &mLifetimeCurve,
        &mVelocityCurve, &mXAccelCurve, &mYAccelCurve,
        &mZAccelCurve, &mResistanceCurve, &mStartSizeCurve,
        &mEndSizeCurve, &mInitialRotationCurve, &mRotationRateCurve,
        &mFrameRateCurve, &mTextureSelectionCurve, &mXPosCurve,
        &mYPosCurve, &mZPosCurve, &mRampSelectionCurve,
        &mDistMapScaleCurve, &mDistMapBeginStrengthCurve, &mDistMapEndStrengthCurve,
        &mDistMapUShiftRateCurve, &mDistMapVShiftRateCurve, &mDistMapRotationRateCurve
    }) {
        curve->mXRange=0;
        curve->mKeys.clear();
    }
}

void RTrailBlueprint::Reset() {                                               // 0x55c980
    mHighFidelity=mMedFidelity=mLowFidelity=true;
    mLifetime=mTrailLength=mSize=mSortOrder=0;
    mBlendMode=0;
    mLODCutoff=100;
    mTextureRepeatRate=0;
    mRepeatTexture.clear();
    mRampTexture.clear();
    mEmitIfVisible=mCatchupEmit=true;
}

void RBeamBlueprint::Reset() {                                                // 0x55c9e0
    mHighFidelity=mMedFidelity=mLowFidelity=true;
    mLength=10;
    mLifetime=mThickness=1;
    mUShift=mVShift=0;
    mTextureName.clear();
    mStartColor=mEndColor={1,1,1,0};
    mLODCutoff=100;
    mRepeatRate=0;
    mBlendmode=3;
}

void EFX_RegisterBlueprintReflection() {
    EFX_RegisterCurveReflection();
    RegisterResourceId();
    static BlueprintType<REffectBlueprint> effect(
        "REffectBlueprint",".?AVREffectBlueprint@Moho@@",DefineEffect);       // 0x55ca70
    static BlueprintType<RTrailBlueprint> trail(
        "RTrailBlueprint",".?AVRTrailBlueprint@Moho@@",DefineTrail);          // 0x55cc20
    static BlueprintType<REmitterBlueprint> emitter(
        "REmitterBlueprint",".?AVREmitterBlueprint@Moho@@",DefineEmitter);    // 0x55ce90
    static BlueprintType<RBeamBlueprint> beam(
        "RBeamBlueprint",".?AVRBeamBlueprint@Moho@@",DefineBeam);             // 0x55d510
    RegisterBlueprintArchive<REmitterBlueprint,&RRuleGameRules::FindEmitter,true>();
    RegisterBlueprintArchive<RTrailBlueprint,&RRuleGameRules::FindTrail,true>();
    RegisterBlueprintArchive<RBeamBlueprint,&RRuleGameRules::FindBeam,true>();
}

} // namespace Moho
