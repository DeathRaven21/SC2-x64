#include "RuntimeEffect.h"
#include "AnimTexture.h"
#include "EffectBlueprint.h"
#include "EffectRandom.h"
#include "DrawCull.h"
#include "Entity.h"
#include "HeightMap.h"
#include "LuaVectorMath.h"
#include "RotationMath.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimulationControl.h"
#include "StatValues.h"
#include "WorldParticles.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
using Vec=gpg::Vector3;

int Convert(float value) {
    return value>=-2147483648.f && value<2147483648.f ?
           int(value):std::numeric_limits<int>::min();
}

Vec Point(const gpg::Matrix4& m,Vec p) {
    const auto& r=m.row;
    Vec result;
    for (unsigned i=0;i<3;++i)
        result[i]=r[2][i]*p.z+r[1][i]*p.y+r[0][i]*p.x+r[3][i];
    return result;
}

Vec Direction(const gpg::Matrix4& m,Vec p) {
    const auto& r=m.row;
    Vec result;
    for (unsigned i=0;i<3;++i)
        result[i]=r[1][i]*p.y+r[2][i]*p.z+r[0][i]*p.x;
    return result;
}

Vec RandomSpread(CMersenneTwister& random,float size) {
    const float z=float(random.Unit()-.5);
    Vec d{float(random.Unit()-.5),0,z};
    draw::Normalize(d);
    return d*float((random.Unit()-.5)*size);
}

bool Water(const CEfxEmitter& emitter,Vec& position) {
    const auto& sim=emitter.Owner().GetSim();
    const auto& p=emitter.mParameters;
    if (!(p[23]>0 || p[24]>0)) return true;
    if (!sim.mMap) return false;
    if (p[23]>0) emitter.SnapToWaterline(position);
    if (p[24]>0) {
        const float water=sim.mMap->WaterElevation();
        float height=float(sim.mMap->Heights().View().Sample(position.x,position.z));
        if (height>water) return false;
        position.y=water+.01f;
    }
    return true;
}

int RenderVariant(const float* p) {
    const int animated=p[8]>1 || p[14]>1;
    if (p[12]>0) return animated+2;
    if (p[17]>0) return animated+4;
    if (p[15]>0) return animated+10;
    return animated;
}
} // namespace

bool CEfxEmitter::Visible(const draw::Camera& camera) {                       // 0x73dbe0
    if ((mParameters[19]>0 && EffectLOD(camera,mPosition)>mParameters[19]) ||
        (mParameters[20]>0 && !draw::Visible(camera.world,gpg::Sphere{mPosition,5})))
        return mVisibility.Rejected();
    auto& sim=Owner().GetSim();
    return mArmy==-1 || sim.mPreviousFocusArmy==unsigned(mArmy) ||
           mVisibility.InSight(sim,mPosition);
}

void CEfxEmitter::SnapToWaterline(Vec& position) const {                      // 0x73dd50
    const float water=Owner().GetSim().mMap->WaterElevation();
    position.y=mParameters[16]<-101.f ? std::min(water-.01f,position.y):std::max(water+.01f,position.y);
}

bool CEfxEmitter::CanEmit() {                                                // 0x73ddd0
    auto& state=Owner().GetSim().mControl;
    if (state) {
        for (const auto& camera:state->mCameras) {
            if (Visible(camera) && (!mAttached || !(mParameters[19]>0) ||
                EffectLOD(camera,mPosition)<=mParameters[19])) return true;
        }
    }
    ++mPending;
    return false;
}

bool CEfxEmitter::Expired() {                                                // 0x73dee0
    auto* source=mSource.mParent.Get();
    if ((mParameters[4]>=0 && float(mPending)+mParameters[3]>=mParameters[4]) ||
        (mAttached && (!source || source->mUnknown1A1))) return true;
    if (!(mParameters[22]>0)) return false;
    auto& state=Owner().GetSim().mControl;
    if (state) for (const auto& camera:state->mCameras) {
        if (!Visible(camera)) continue;
        mParameters[22]=0;
        return false;
    }
    return true;
}

void CEfxEmitter::Prepare(CMersenneTwister& random) {                         // 0x73e000
    mCurveMask=0;                                                            // 0x73da80
    for (unsigned i=0;i<mCurves.size();++i)
        if (mCurves[i].IsConstant()) mCurveMask|=1u<<i;
    mHistoryLimit=Convert(std::ceil(mCurves[1].Peak()));
    auto& out=mParticle;
    out.flags[0]=mBlueprint && mBlueprint->mParticleResistance;
    if (mBlueprint && !mBlueprint->mDistortionMapTexture.empty()) out.flags[1]=true;
    const auto sample=[&](unsigned index) { return mCurves[index].Evaluate(0,random); };
    const float scale=mParameters[18];
    auto vector=[&](unsigned index,Vec& dst) {
        if ((mCurveMask&(7u<<index))!=(7u<<index)) return;
        for (unsigned j=0;j<3;++j) dst[j]=float(sample(index+j))*scale;
    };
    if (mCurveMask&(1<<13)) out.scale=float(sample(13));
    vector(3,out.position);
    vector(10,out.acceleration);
    vector(7,out.velocity);
    if (mCurveMask&(1<<1)) out.lifetime=std::max(0.f,float(sample(1)));
    auto& p=out.parameters;
    if (mCurveMask&(1<<14)) p[5]=float(sample(14)*scale);
    if (mCurveMask&(1<<15)) p[6]=float(sample(15)*scale);
    if (mCurveMask&(1<<20)) p[4]=float(sample(20));
    p[9]=mParameters[16];
    p[1]=1.f/mParameters[8];
    p[3]=1.f/mParameters[14];
    // The template uses the frame-rate bit for both rate and initial strip.
    if (mCurveMask&(1<<18)) {
        p[0]=float(sample(18));
        p[2]=float(std::floor(sample(19))*p[3]);
    }
    for (unsigned i=0;i<6;++i)
        if (mCurveMask&(1<<(21+i))) out.extra[i]=float(sample(21+i));
    out.first=RenderVariant(mParameters.begin());
    if (!(out.first&1)) p[2]=0;
    if (mCurveMask&(1<<17)) p[8]=float(sample(17)*draw::RadiansPerDegree);
    for (unsigned i=0;i<3;++i) out.textures[i]=mTextures[i];
    out.blend=SWorldParticle::BlendMode(Convert(mParameters[7]));
    mPrepared=true;
}

void CEfxEmitter::Emit(int history,CMersenneTwister& random) {                 // 0x73e6a0
    auto* p=mParameters.begin();
    const float start=p[3]-float(history);
    const float t=FloatModulo(start,p[5]);
    mEmission=float(mCurves[0].Evaluate(t,random)+mEmission);
    const float whole=std::floor(mEmission);
    const int count=Convert(whole);
    mEmission-=whole;
    gpg::Matrix4 matrix;
    const bool interpolate=p[13]>0;
    if (!interpolate) Sample(matrix,0,history);
    const float spacing=interpolate && count>0 ? 1.f/float(count):0;
    const float scale=p[18];
    auto& sim=Owner().GetSim();
    float fraction=0;
    for (int n=0;n<count;++n,fraction+=spacing) {
        const float time=FloatModulo(start+fraction,p[5]);
        auto sample=[&](unsigned index) { return mCurves[index].Evaluate(time,random); };
        auto vector=[&](unsigned i,Vec cached) {
            if ((mCurveMask&(7u<<i))==(7u<<i)) return cached;
            float x=float(sample(i)),y=float(sample(i+1));
            return Vec{x*scale,y*scale,float(sample(i+2)*scale)};
        };
        Vec local=vector(3,mParticle.position);
        if (interpolate && !Sample(matrix,fraction,history)) return;
        auto out=mParticle;
        auto position=Point(matrix,local+Vector(0));
        if (!Water(*this,position)) continue;
        out.position=position+RandomSpread(random,float(sample(2)*scale));
        out.acceleration=vector(10,out.acceleration);
        if (p[10]>0) out.acceleration=Direction(matrix,out.acceleration);
        out.acceleration.y-=p[11]*.02f;
        out.velocity=vector(7,out.velocity);
        if (p[9]>0) out.velocity=Direction(matrix,out.velocity);
        const double speed=sample(6);
        for (unsigned j=0;j<3;++j) out.velocity[j]=float(out.velocity[j]*speed);
        out.scale=float(sample(13));
        out.startTime=fraction-float(history);
        auto varying=[&](unsigned i) { return !(mCurveMask&(1u<<i)); };
        if (varying(1)) out.lifetime=std::max(0.f,float(sample(1)));
        auto& a=out.parameters;
        if (varying(14)) a[5]=float(sample(14)*scale);
        if (varying(15)) a[6]=float(sample(15)*scale);
        if (varying(20)) a[4]=float(sample(20));
        if (varying(18)) a[0]=float(sample(18));
        if (varying(19)) a[2]=float(std::floor(sample(19))*a[3]);
        if (p[15]>0) {
            Vec forward{matrix.row[2][0],matrix.row[2][1],matrix.row[2][2]};
            if (p[17]>0) {
                draw::Normalize(forward);
                a[7]=float(draw::Atan2(-forward.x,forward.z));
            } else out.velocity=forward;
        } else a[7]=float(sample(16)*draw::RadiansPerDegree);
        if (varying(17)) a[8]=float(sample(17)*draw::RadiansPerDegree);
        for (unsigned j=0;j<6;++j) if (varying(21+j)) out.extra[j]=float(sample(21+j));
        SIM_WorldParticles(sim).particles.push_back(std::move(out));
    }
}

void CEfxEmitter::Update() {                                                 // 0x73f320
    if ((mAttached || mParameters[22]>0) && unsigned(Owner().GetSim().mTick)%3==0) {
        // The tick sums transformed axes in Z,Y,X order. Placed uses Y,X,Z.
        gpg::Matrix4 matrix;
        Sample(matrix,0,0);
        mPosition=Point(matrix,Vector(0));
    }
    if (Expired()) { Destroy();return; }
    if (!CanEmit()) return;
    static auto* active=EngineStats::Get().GetItem("Render_ActiveEmitters");
    active->Add(1);
    auto& source=effect_detail::RandomSource::Get();
    std::lock_guard<std::mutex> lock(source.mutex);
    if (!mPrepared) Prepare(source.generator);
    mPending=std::min({mPending,24,mHistoryLimit});
    for (int n=mPending;n>0;--n) Emit(n,source.generator);
    mPending=0;
    Emit(0,source.generator);
    mParameters[3]+=mParameters[6];
}
} // namespace Moho
