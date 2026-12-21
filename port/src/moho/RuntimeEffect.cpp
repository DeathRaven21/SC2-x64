#include "RuntimeEffect.h"
#include "BeamGeometry.h"
#include "BlueprintType.h"
#include "EffectBlueprint.h"
#include "Entity.h"
#include "EntitySpatial.h"
#include "InstanceCounter.h"
#include "LuaFactory.h"
#include "MatrixOps.h"
#include "Orientation.h"
#include "Sim.h"
#include "SimulationControl.h"
#include "WorldParticles.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter instances{"class Moho::IEffect"};

template<class T,class Base> struct EffectType final : gpg::RType {
    EffectType(const char* name,const char* decorated) : mName(name) {
        gpg::RTYPE_Register(&typeid(T),this,decorated);
    }
    void Init() override {
        mSize=sizeof(T);
        auto* base=gpg::RTYPE_Of<Base>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return mName; }
    const char* mName;
};

template<class T> void RegisterConcrete(BlueprintType<T>& type) {
    type.template Base<CEffectImpl>();
    type.Defaults();
}

void ResetBeamPoses(SWorldBeam& beam) {                                        // 0x7374c0
    // Both pose histories, even the endpoint without a parent, start at identity.
    for (auto& t:beam.start) t={{1,0,0,0},{}};
    for (auto& t:beam.end) t={{1,0,0,0},{}};
}

void ResetHistory(Entity& e) {                                                 // 0x75e430
    if (!e.mSpatial) e.mSpatial=std::make_unique<EntitySpatialState>();
    e.mSpatial->history=std::make_unique<EntityPoseHistory>();
}
const VTransform& Past(const Entity& e,int sample) {                          // 0x75eff0
    const auto& h=*e.mSpatial->history;
    int index=(int(h.index)-sample)%25;
    return h.poses[index<0 ? index+25:index];
}
} // namespace

void EFFECT_InitParticle(SWorldParticle& particle) {                           // 0x73cfc0
    particle.scale=.07f;
    particle.parameters[5]=particle.parameters[6]=1;
    particle.second=-1;
    particle.blend=SWorldParticle::BlendMode(3);
}

LuaMetatableFactory& EffectPrototype() {                                       // 0x69f600
    static LuaMetatableFactory prototype;
    return prototype;
}
void RegisterRuntimeEffects() {
    CScriptObject::RegisterReflection();
    static EffectType<IEffect,CScriptObject> effect("IEffect",".?AVIEffect@Moho@@");
    static EffectType<CEffectImpl,IEffect> impl("CEffectImpl",".?AVCEffectImpl@Moho@@");
    static BlueprintType<CEfxBeam> beam("CEfxBeam",".?AVCEfxBeam@Moho@@",RegisterConcrete<CEfxBeam>);
    static BlueprintType<CEfxEmitter> emitter("CEfxEmitter",".?AVCEfxEmitter@Moho@@",RegisterConcrete<CEfxEmitter>);
    static BlueprintType<CEfxTrailEmitter> trail("CEfxTrailEmitter",".?AVCEfxTrailEmitter@Moho@@",
                                                  RegisterConcrete<CEfxTrailEmitter>);
}

CEffectImpl::CEffectImpl()
    : mOwner(nullptr),mArmy(-1),mMatrix(VTransform{{1,0,0,0},{}}.ToMatrix()) {
    RegisterRuntimeEffects();
    instances.Update(1);
}

CEffectImpl::CEffectImpl(CEffectManagerImpl& owner,int army,bool script) : CEffectImpl() {
    mOwner=&owner;
    mArmy=army;
    if (script && owner.GetSim().mLua)
        Initialize(EffectPrototype().Get(owner.GetSim().mLua));                // 0x73c0d0
}

CEffectImpl::~CEffectImpl() { instances.Update(-1); }

CEffectManagerImpl& CEffectImpl::Owner() const {
    auto* owner=dynamic_cast<CEffectManagerImpl*>(mOwner);
    if (!owner) throw std::logic_error("effect has no simulation manager");
    return *owner;
}

void CEffectImpl::Destroy() {
    if (mOwner) mOwner->Destroy(*this);
}
void CEffectImpl::SetTexture(unsigned slot,const char* name) {
    if (slot>=mTextures.size()) throw std::out_of_range("effect texture");
    mTextures[slot].reset(name && *name ? new CParticleTexture(name):nullptr);
}

const std::string* CEffectImpl::TextureName(unsigned slot) const {
    if (slot>=mTextures.size()) throw std::out_of_range("effect texture");
    static const std::string empty;
    auto* texture=mTextures[slot].get();
    return texture ? &texture->GetName() : &empty;
}
ParticleTexturePtr CEffectImpl::Texture(unsigned slot) const {
    if (slot>=mTextures.size()) throw std::out_of_range("effect texture");
    return mTextures[slot];
}

float CEffectImpl::Parameter(unsigned slot) const {                            // 0x736050
    if (slot>=mParameters.size()) throw std::out_of_range("effect parameter");
    return gpg::LoadX87(mParameters[slot]);
}
gpg::Vector3 CEffectImpl::Vector(unsigned i) const {                            // 0x736060
    return {Parameter(i),Parameter(i+1),Parameter(i+2)};
}
Vector4f CEffectImpl::Color(unsigned i) const {                                  // 0x736090
    return {Parameter(i),Parameter(i+1),Parameter(i+2),Parameter(i+3)};
}
void CEffectImpl::SetParameter(unsigned i,float x) {
    if (i>=mParameters.size()) throw std::out_of_range("effect parameter");
    mParameters[i]=x;
    Changed(i,1);
}
void CEffectImpl::SetVector(unsigned i,const gpg::Vector3& v) {
    if (i>mParameters.size() || mParameters.size()-i<3)
        throw std::out_of_range("effect vector");
    mParameters[i]=gpg::LoadX87(v.x);
    mParameters[i+1]=gpg::LoadX87(v.y);
    mParameters[i+2]=gpg::LoadX87(v.z);
    Changed(i,3);
}
void CEffectImpl::SetParameters(unsigned i,const float* values,unsigned n) {
    if (i>mParameters.size() || n>mParameters.size()-i)
        throw std::out_of_range("effect parameter range");
    std::copy_n(values,n,mParameters.begin()+i);
    Changed(i,n);
}

void CEffectImpl::Attach(Entity& e,int bone) {                                   // 0x73a7e0
    mSource.mParentBone=std::max(-2,bone);
    Attach(e);
}
void CEffectImpl::Attach(Entity& e) {                                            // 0x73a830
    mSource.mParent.Set(&e);
    mAttached=true;
    ResetHistory(e);
    Placed();
}
void CEffectImpl::Place(Entity& e) {                                             // 0x73a930
    auto p=e.mVariable.mTransform28.position;
    float values[]{p.x,p.y,p.z};
    SetParameters(0,values,3);
    Placed();
}
void CEffectImpl::Place(Entity& e,int bone) {                                    // 0x73a9c0
    mMatrix=draw::Compose(e.mVariable.mTransform28,e.LocalPose(bone)).ToMatrix();
    Placed();
}
void CEffectImpl::Place(const gpg::Vector3& p,const gpg::Vector3& d) {            // 0x73a860
    float length=float(draw::Sqrt(d.x*d.x+d.y*d.y+d.z*d.z));
    auto dir=length>0 ? d*(1.f/length):gpg::Vector3{};
    mMatrix=VTransform{draw::OrientFromDir(dir),p}.ToMatrix();
    Placed();
}
bool CEffectImpl::Sample(gpg::Matrix4& matrix,float t,int history) const {
    auto* e=mSource.mParent.Get();
    if (!e) { matrix=mMatrix; return true; }
    bool valid=true;
    VTransform a,b;
    if (history>0 && e->mSpatial && e->mSpatial->history) {
        a=Past(*e,history-1);
        b=Past(*e,history);
    } else {
        t*=e->mPendingScale;
        if (t>1) { valid=false; t=1; }
        a=e->mVariable.mTransform28;
        b=e->mPendingCoords;
    }
    VTransform pose{draw::Nlerp(a.rotation,b.rotation,t),(b.position-a.position)*t+a.position};
    if (mSource.mParentBone!=-1) pose=draw::Compose(pose,e->LocalPose(mSource.mParentBone));
    matrix=pose.ToMatrix();
    return valid;
}

CEfxEmitter::CEfxEmitter() { EFFECT_InitParticle(mParticle); }

CEfxEmitter::CEfxEmitter(CEffectManagerImpl& owner,const gpg::Vector3& p,
                         REmitterBlueprint* bp,int army,bool script)
    : CEffectImpl(owner,army,script),mBlueprint(bp) {                             // 0x73d2b0
    mParameters.resize(26,0);
    mTextures.resize(3);
    mParameters[0]=p.x;
    mParameters[1]=p.y;
    mParameters[2]=p.z;
    EFFECT_InitParticle(mParticle);
    mParameters[6]=mParameters[18]=1;
    if (bp) {
        const REmitterBlueprintCurve* curves[]{
            &bp->mEmitRateCurve,&bp->mLifetimeCurve,&bp->mSizeCurve,
            &bp->mXPosCurve,&bp->mYPosCurve,&bp->mZPosCurve,&bp->mVelocityCurve,
            &bp->mXDirectionCurve,&bp->mYDirectionCurve,&bp->mZDirectionCurve,
            &bp->mXAccelCurve,&bp->mYAccelCurve,&bp->mZAccelCurve,&bp->mResistanceCurve,
            &bp->mStartSizeCurve,&bp->mEndSizeCurve,&bp->mInitialRotationCurve,
            &bp->mRotationRateCurve,&bp->mFrameRateCurve,&bp->mTextureSelectionCurve,
            &bp->mRampSelectionCurve,&bp->mDistMapScaleCurve,&bp->mDistMapBeginStrengthCurve,
            &bp->mDistMapEndStrengthCurve,&bp->mDistMapUShiftRateCurve,
            &bp->mDistMapVShiftRateCurve,&bp->mDistMapRotationRateCurve
        };
        for (unsigned i=0;i<mCurves.size();++i) mCurves[i].Assign(*curves[i]);
        mParameters[4]=bp->mLifetime;
        mParameters[5]=bp->mRepeattime;
        mParameters[7]=float(bp->mBlendmode);
        mParameters[8]=bp->mTextureFramecount;
        mParameters[9]=bp->mLocalVelocity;
        mParameters[10]=bp->mLocalAcceleration;
        mParameters[11]=bp->mGravity;
        mParameters[12]=bp->mAlignRotation;
        mParameters[13]=bp->mInterpolateEmission;
        mParameters[14]=bp->mTextureStripcount;
        mParameters[15]=bp->mAlignToBone;
        mParameters[16]=bp->mSortOrder;
        mParameters[17]=bp->mFlat;
        mParameters[19]=bp->mLODCutoff;
        mParameters[20]=bp->mEmitIfVisible;
        mParameters[21]=bp->mCatchupEmit;
        mParameters[22]=bp->mCreateIfVisible;
        mParameters[23]=bp->mSnapToWaterline;
        mParameters[24]=bp->mOnlyEmitOnWater;
        mParameters[25]=bp->mParticleResistance;
        SetTexture(0,bp->mTexture.c_str());
        SetTexture(1,bp->mRampTexture.c_str());
        SetTexture(2,bp->mDistortionMapTexture.c_str());
    }
    Placed();
}

void CEfxEmitter::SetCurve(unsigned index,const SEfxCurve& value) {            // 0x73daf0
    mCurves.at(index)=value;
    CurveChanged(index);
}

void CEfxEmitter::Placed() {                                                  // 0x73d9a0
    gpg::Matrix4 m;
    Sample(m,0,0);
    const auto v=Vector(0);
    for (unsigned i=0;i<3;++i)
        mPosition[i]=m.row[1][i]*v.y+m.row[0][i]*v.x+m.row[2][i]*v.z+m.row[3][i];
}

CEfxBeam::CEfxBeam() { ResetBeamPoses(mBeam); }

CEfxBeam::CEfxBeam(CEffectManagerImpl& owner,int army) : CEffectImpl(owner,army,true) {
    mParameters.resize(21,0);
    mTextures.resize(2);
    ResetBeamPoses(mBeam);
}

CEfxBeam::CEfxBeam(CEffectManagerImpl& owner,const BeamParameters& p)
    : CEfxBeam(owner,p.army) {                                                  // 0x7364b0
    mParameters[20]=150.f;
    SetParameters(0,&p.start.x,3);
    SetParameters(3,&p.end.x,3);
    mParameters[6]=p.length;
    SetParameters(8,p.color,4);
    SetParameters(12,p.color,4);
    SetTexture(0,p.texture.c_str());
    mParameters[16]=p.thickness;
    mParameters[17]=p.uShift;
    mParameters[18]=p.vShift;
    mParameters[19]=p.repeat;
    mBlend=p.blend;
    Refresh();
}

CEfxBeam::CEfxBeam(CEffectManagerImpl& owner,RBeamBlueprint* bp,int army)
    : CEfxBeam(owner,army) {                                                    // 0x736260
    if (bp) {
        mParameters[6]=bp->mLength;
        mParameters[7]=bp->mLifetime;
        for (unsigned i=0;i<4;++i) {
            mParameters[8+i]=bp->mStartColor[i];
            mParameters[12+i]=bp->mEndColor[i];
        }
        mParameters[16]=bp->mThickness;
        mParameters[17]=bp->mUShift;
        mParameters[18]=bp->mVShift;
        mParameters[19]=bp->mRepeatRate;
        mParameters[20]=bp->mLODCutoff;
        mBlend=bp->mBlendmode;
        SetTexture(0,bp->mTextureName.c_str());
    }
    Refresh();
}
void CEfxBeam::Refresh() {
    for (unsigned i=0;i<2;++i) {
        mBeam.color[i]=Color(8+i*4);
        mBeam.textures[i]=mTextures[i];
        mBeam.textureParameters[i]=Parameter(17+i);
    }
    mBeam.width=Parameter(16);
    mBeam.textureRepeat=Parameter(19);
    mBeam.blend=SWorldBeam::BlendMode(mBlend);
}

bool CEfxBeam::UpdateEndpoints() {                                            // 0x736920
    if (!mAttached) {
        mBeam.separateEnd=false;
        mBeam.start[0]=mBeam.start[1]={{1,0,0,0},{}};
        mBeam.rate=1;
        mBeam.offset[0]=Vector(0);
        mBeam.offset[1]=Vector(3);
        mRefresh=false;
        return true;
    }
    auto* e=mSource.mParent.Get();
    if (!e || e->mUnknown1A1) { Destroy(); return false; }
    mBeam.start[0]=VTransform::Load(e->mVariable.mTransform28);
    mBeam.start[1]=VTransform::Load(e->mPendingCoords);
    mBeam.rate=e->mPendingScale;
    auto* end=mTarget.mParent.Get();
    mBeam.separateEnd=end!=nullptr;
    if (end) {
        mBeam.end[0]=VTransform::Load(end->mVariable.mTransform28);
        mBeam.end[1]=VTransform::Load(end->mPendingCoords);
        mBeam.offset[0]=draw::TransformPoint(e->LocalPose(mSource.mParentBone),Vector(0));
        mBeam.offset[1]=draw::TransformPoint(end->LocalPose(mTarget.mParentBone),Vector(3));
    } else {
        mBeam.offset[0]=Vector(0);
        const float length=Parameter(6);
        // Multiplication by the forward axis preserves negative zero.
        mBeam.offset[1]={length*0.f,length*0.f,length};
        if (mSource.mParentBone!=-1) {
            auto bone=e->LocalPose(mSource.mParentBone);
            for (auto& offset:mBeam.offset) offset=draw::TransformPoint(bone,offset);
        }
        for (unsigned i=0;i<2;++i)
            mBeam.end[i].position=draw::TransformPoint(mBeam.start[i],mBeam.offset[1]);
    }
    if (mRefresh && !e->AsUnit() && !e->AsProjectile()) mRefresh=false;
    return true;
}

void CEfxBeam::Update() {                                                     // 0x736d40
    if (!mAttached && Parameter(7)>0) {
        SetParameter(7,Parameter(7)-1);
        if (Parameter(7)<=0) { Destroy(); return; }
    }
    if (mRefresh && !UpdateEndpoints()) return;
    auto& sim=Owner().GetSim();
    if (!sim.mControl) return;
    for (const auto& camera:sim.mControl->mCameras) {
        if (Visible(camera)) {
            SIM_WorldParticles(sim).beams.push_back(mBeam);                     // 0x4c3730
            return;
        }
    }
}
} // namespace Moho
