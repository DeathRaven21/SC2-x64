#include "UnitMotion.h"
#include "BoundsTree.h"
#include "CommandQueue.h"
#include "Sim.h"
#include "SimArmy.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <limits>

namespace Moho {
namespace {
gpg::Vector3 LoadPoint(gpg::Vector3 p) {
    return {gpg::LoadX87(p.x),gpg::LoadX87(p.y),gpg::LoadX87(p.z)};
}

float Limit(float n,int lo,int hi) {
    float result=n>float(lo)?n:float(lo);
    return float(hi)>result?result:float(hi);
}
} // namespace

void CUnitMotion::HoldPosition(const gpg::Vector3* point) {
    mUnknown8C=true;
    if (mUnit->mUnknown9AF && !mUnit->HasState(9) && !mUnit->HasState(8) && !mUnit->HasState(21))
        mTargetLayer=LAYER_Air;
    mDestination=LoadPoint(point ? *point : mUnit->GetPosition());
}

void CUnitMotion::FacePosition(const gpg::Vector3& point) {
    auto p=mUnit->GetPosition();
    SetHeading({point.x-p.x,point.y-p.y,point.z-p.z});
}

void CUnitMotion::SetDestination(const gpg::Vector3& point,const gpg::Vector3& direction,
                                 ELayer layer) {
    auto* sim=mUnit->mSim;
    const auto& map=*sim->mMap;
    mUnknown8C=false;
    mDestination=LoadPoint(point);
    bool full=mUnit->mArmy && mUnit->mArmy->Flag194();
    auto area=full ? gpg::Rect2i{0,0,map.Width(),map.Height()} : map.PlayableArea();
    mDestination.x=Limit(mDestination.x,area.x0,area.x1);
    mDestination.z=Limit(mDestination.z,area.y0,area.y1);
    if (layer!=LAYER_None) mTargetLayer=layer;
    if (!mUnit->mCommandQueue || !mUnit->mCommandQueue->Front()) mLastIdleTick=sim->mTick;

    const auto& air=mUnit->GetUnitBlueprint()->mAir;
    if (air.mCanFly) mUnit->mUnitVariable.mUnknown20&=~std::int64_t(0xc00);
    auto dir=direction;
    if (draw::CompareVectorBytes(dir,{}) && draw::Normalize(dir)!=0) {
        mDirection=dir;
        return;
    }
    if (!air.mCanFly) {
        mDirection=LoadPoint(direction);
        return;
    }
    // Aircraft compute their heading from the requested, unclamped point.
    const auto& old=mUnit->GetPosition();
    float x=point.x-old.x,z=point.z-old.z;
    float length=std::sqrt(x*x+z*z);
    if (length>air.mStartTurnDistance) {
        if (length!=0) {
            float inv=1.f/length;
            mDirection={x*inv,0.f*inv,z*inv};
        } else {
            float invalid=std::numeric_limits<float>::max();
            mDirection={invalid,invalid,invalid};
        }
    }
}

void CUnitMotion::UpdateSurface(const gpg::Vector3& p) {
    auto layer=mUnit->mVariable.mLayer;
    const auto& map=*mUnit->mSim->mMap;
    if (layer&(LAYER_Land|LAYER_Seabed)) mSurface=float(map.TerrainHeight(p.x,p.z));
    else if (layer&(LAYER_Water|LAYER_Sub)) mSurface=map.WaterElevation();
    else if (layer&LAYER_Air) mSurface=map.HighestAt(p);
}

void CUnitMotion::Warp(const VTransform& pose) {
    mUnit->SetPending(pose,1.f);
    mUnit->ApplyPending();
    mUnit->ApplyPending();
    SetDestination(pose.position,{},LAYER_None);
    UpdateSurface(pose.position);
    if (mUnit->mVariable.mLayer==LAYER_Land) mUnknown90=true;
}
} // namespace Moho
