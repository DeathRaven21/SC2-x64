#include "EffectManager.h"
#include "EffectBlueprint.h"
#include "GameRules.h"
#include "Entity.h"
#include "RuntimeEffect.h"
#include "Sim.h"
#include "SimulationControl.h"
#include "WorldParticles.h"
#include "StatValues.h"
#include <stdexcept>

namespace Moho {

namespace {
bool Enabled(const REffectBlueprint& bp,unsigned fidelity) {
    unsigned mask=(unsigned(bp.mHighFidelity)<<2)|(unsigned(bp.mMedFidelity)<<1)
                  |unsigned(bp.mLowFidelity);
    return (mask&(1u<<(fidelity&31)))!=0;
}
} // namespace

template<class Place>
IEffect* CEffectManagerImpl::Create(const char* name,int army,bool flag,Place place,
                                    const gpg::Vector3* initial) {
    auto* bp=name && mSim && mSim->mRules ? mSim->mRules->FindEmitter(name) : nullptr;
    // The position-only factory accepts a null name for an unconfigured emitter.
    if (!bp && (name || !initial)) return nullptr;
    auto p=initial ? *initial:gpg::Vector3{};
    auto item=mFactory && bp ? mFactory->Create(*this,p,*bp,army,flag)
                             : std::make_unique<CEfxEmitter>(*this,p,bp,army,flag);
    if (!item) throw std::runtime_error("particle emitter creation failed");
    item->MoveToTailOf(&mActive);
    place(*item);
    if (bp && !Enabled(*bp,mFidelity)) Destroy(*item);
    return item.release();
}

IEffect* CEffectManagerImpl::CreateAtPosition(const gpg::Vector3& p,const char* name,int army,bool flag) {
    return Create(name,army,flag,[](CEffectInstance&) {},&p);                 // 0x73f980
}

IEffect* CEffectManagerImpl::CreateAttached(Entity& e,int bone,const char* name,int army,bool flag) {
    return Create(name,army,flag,[&](CEffectInstance& i) { i.Attach(e,bone); }); // 0x73fb10
}

IEffect* CEffectManagerImpl::CreateAt(const gpg::Vector3& p,const gpg::Vector3& d,
                                     const char* name,int army,bool flag) {
    return Create(name,army,flag,[&](CEffectInstance& i) { i.Place(p,d); });     // 0x73fcc0
}

IEffect* CEffectManagerImpl::CreateDetached(Entity& e,int bone,const char* name,int army,bool flag) {
    return Create(name,army,flag,[&](CEffectInstance& i) { i.Place(e,bone); });  // 0x73fe60
}

IEffect* CEffectManagerImpl::CreateAtEntity(Entity& e,const char* name,int army,bool flag) {
    return Create(name,army,flag,[&](CEffectInstance& i) { i.Place(e); });       // 0x740010
}

IEffect* CEffectManagerImpl::CreateOnEntity(Entity& e,const char* name,int army,bool flag) {
    return Create(name,army,flag,[&](CEffectInstance& i) { i.Attach(e); });      // 0x7401c0
}

IEffect* CEffectManagerImpl::CreateCustomBeam(const BeamParameters& params) {  // 0x737820
    auto beam=std::make_unique<CEfxBeam>(*this,params);
    if (params.entity) {
        if (params.bone==-1) beam->Attach(*params.entity);
        else beam->Attach(*params.entity,params.bone);
    }
    beam->MoveToTailOf(&mActive);
    return beam.release();
}

CEffectInstance* CEffectManagerImpl::CreateBeam(RBeamBlueprint* bp,int army) { // 0x7378e0
    auto beam=std::make_unique<CEfxBeam>(*this,bp,army);
    beam->MoveToTailOf(&mActive);
    if (bp && !Enabled(*bp,mFidelity)) Destroy(*beam);
    return beam.release();
}

IEffect* CEffectManagerImpl::CreateDetachedBeam(Entity& source,int first,Entity& dest,int last,
                                                RBeamBlueprint* bp,int army) { // 0x7379c0
    auto beam=std::make_unique<CEfxBeam>(*this,bp,army);
    beam->MoveToTailOf(&mActive);
    auto a=source.WorldPose(first).position;
    auto b=dest.WorldPose(last).position;
    beam->SetParameters(0,&a.x,3);
    beam->SetParameters(3,&b.x,3);
    if (bp && !Enabled(*bp,mFidelity)) Destroy(*beam);
    return beam.release();
}

IEffect* CEffectManagerImpl::AttachBeam(Entity& source,int first,Entity& dest,int last,
                                       RBeamBlueprint* bp,int army) {           // 0x737b40
    auto beam=std::make_unique<CEfxBeam>(*this,bp,army);
    beam->MoveToTailOf(&mActive);
    beam->Attach(source,first);
    beam->mTarget.mParent.Set(&dest);
    beam->mTarget.mParentBone=std::max(0,last);
    if (bp && !Enabled(*bp,mFidelity)) Destroy(*beam);
    return beam.release();
}

IEffect* CEffectManagerImpl::CreateTrail(Entity& e,int bone,const char* name,int army,bool flag) {
    auto* bp=name && mSim && mSim->mRules ? mSim->mRules->FindTrail(name):nullptr;       // 0x757980
    if (!bp) return nullptr;
    auto trail=std::make_unique<CEfxTrailEmitter>(*this,gpg::Vector3{},*bp,army,flag);
    trail->MoveToTailOf(&mActive);
    trail->Attach(e,bone);
    if (!Enabled(*bp,mFidelity)) Destroy(*trail);
    return trail.release();
}

void CEffectManagerImpl::CreateLightParticle(const gpg::Vector3& position,
        const std::string& texture,const std::string& ramp,float size,float lifetime,int army) { // 0x74e530
    if (ramp.empty()) return;
    SWorldParticle particle;
    EFFECT_InitParticle(particle);
    particle.position=position;
    particle.lifetime=lifetime;
    auto image=[](const std::string& name) {
        return new CParticleTexture(("/textures/particles/"+name+".dds").c_str());
    };
    particle.textures[0].reset(image(texture.empty()?"beam_white_01":texture));
    particle.textures[1].reset(image(ramp));
    particle.parameters[5]=particle.parameters[6]=size;
    particle.first=4;
    particle.second=army;
    SIM_WorldParticles(GetSim()).particles.push_back(std::move(particle));
}

void CEffectManagerImpl::Destroy(IEffect& item) {                              // 0x74e1c0
    dynamic_cast<CEffectInstance&>(item).MoveToTailOf(&mExpired);
}

void CEffectManagerImpl::Update() {                                            // 0x74e480
    static auto* active=[] {
        auto* value=EngineStats::Get().GetItem("Render_ActiveEmitters");
        SetStatMode(*value,STAT_PULSE_NONE);
        return value;
    }();
    active->mValue.exchange(0);
    for (auto* p=mActive.mNext;p!=&mActive;) {
        auto* item=static_cast<CEffectInstance*>(p);
        p=p->mNext;                           // An update can expire its own emitter.
        item->Update();
    }
}

void CEffectManagerImpl::Collect() {                                           // 0x74e500
    while (!mExpired.Empty()) delete static_cast<CEffectInstance*>(mExpired.mNext);
}

CEffectManagerImpl::~CEffectManagerImpl() {                                   // 0x74e3e0
    if (!mActive.Empty()) {
        mExpired.mPrev->mNext=mActive.mNext;
        mActive.mNext->mPrev=mExpired.mPrev;
        mExpired.mPrev=mActive.mPrev;
        mActive.mPrev->mNext=&mExpired;
        mActive.mPrev=mActive.mNext=&mActive;
    }
    Collect();
}
} // namespace Moho
