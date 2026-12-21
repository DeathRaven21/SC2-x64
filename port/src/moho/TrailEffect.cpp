#include "RuntimeEffect.h"
#include "DrawMath.h"
#include "EffectBlueprint.h"
#include "Entity.h"
#include "SimulationControl.h"
#include "StatValues.h"
#include "WorldParticles.h"

namespace Moho {
WorldParticleList& SIM_WorldParticles(Sim& sim) {                               // 0x879530
    auto& list=SIM_Control(sim).mWorldParticles;
    if (!list) list=std::make_shared<WorldParticleList>();
    return *list;
}

CEfxTrailEmitter::CEfxTrailEmitter(CEffectManagerImpl& owner,gpg::Vector3 offset,
                                   RTrailBlueprint& bp,int army,bool script)
    : CEffectImpl(owner,army,script),mBlueprint(&bp) {                            // 0x756bc0
    mParameters.resize(6,0);
    mTextures.resize(2);
    mParameters[0]=offset.x;
    mParameters[1]=offset.y;
    mParameters[2]=offset.z;
    mParameters[3]=bp.mLifetime;
    mParameters[4]=bp.mTrailLength;
    mParameters[5]=1;
    SetTexture(0,bp.mRepeatTexture.c_str());
    SetTexture(1,bp.mRampTexture.c_str());
}

bool CEfxTrailEmitter::Expired() const {                                       // 0x757120
    const float life=Parameter(3);
    if (life>=0 && mAge+float(mPending)>=life) return true;
    auto* e=mSource.mParent.Get();
    return mAttached && (!e || e->mUnknown1A1);
}

namespace {
gpg::Vector3 ApplyOffset(const gpg::Matrix4& matrix,gpg::Vector3 p) {
    const auto& r=matrix.row;
    return {r[1][0]*p.y+r[2][0]*p.z+r[0][0]*p.x+r[3][0],
            r[0][1]*p.x+r[1][1]*p.y+r[2][1]*p.z+r[3][1],
            r[0][2]*p.x+r[1][2]*p.y+r[2][2]*p.z+r[3][2]};
}
} // namespace

void CEfxTrailEmitter::Emit(int history) {                                     // 0x757190
    float duration=1.f;
    if (!history) if (auto* e=mSource.mParent.Get()) duration/=e->mPendingScale;
    gpg::Matrix4 start{},finish{};
    Sample(start,0,history);
    Sample(finish,duration,history);
    auto offset=Vector(0);
    WorldTrail trail;
    trail.position[0]=ApplyOffset(start,offset);
    trail.position[1]=ApplyOffset(finish,offset);
    auto direction=trail.position[1]-trail.position[0];
    const float distance=float(draw::Normalize(direction)+mDistance);
    trail.direction[0]=mHasDirection ? mDirection:direction;
    trail.direction[1]=direction;
    trail.startTime[0]=float(-1-history);
    trail.startTime[1]=trail.startTime[0]+duration;
    trail.lifetime=mBlueprint->mTrailLength;
    trail.time=-mTime;
    trail.parameters[0]=mBlueprint->mTextureRepeatRate*mDistance;
    trail.parameters[1]=mBlueprint->mTextureRepeatRate*distance;
    trail.order=mBlueprint->mSortOrder;
    trail.parameter=mBlueprint->mSize;
    trail.textures[0]=mTextures[0];
    trail.textures[1]=mTextures[1];
    trail.blend=SWorldBeam::BlendMode(mBlueprint->mBlendMode);
    mDirection=direction;
    mHasDirection=true;
    mDistance=distance;
    mTime+=1.f;
    SIM_WorldParticles(Owner().GetSim()).trails.push_back(trail);
}

void CEfxTrailEmitter::Update() {                                              // 0x757630
    if (!mBlueprint || Expired()) {
        Destroy();
        return;
    }
    if (!CanEmit()) return;
    static auto* active=EngineStats::Get().GetItem("Render_ActiveEmitters");
    active->Add(1);
    mAge+=float(mPending);
    const int limit=mBlueprint->mTrailLength>=24 ? 24:
                    mBlueprint->mTrailLength>0 ? int(mBlueprint->mTrailLength):0;
    if (mPending>limit) {
        mPending=limit;
        mHasDirection=false;
    }
    if (mPending) mTime=0;
    for (int n=mPending;n>0;--n) Emit(n);
    mPending=0;
    Emit(0);
    mAge+=1;
}
} // namespace Moho
