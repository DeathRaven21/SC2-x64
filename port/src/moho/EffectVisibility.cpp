#include "EffectVisibility.h"
#include "AiReconDB.h"
#include "Camera.h"
#include "DrawCull.h"
#include "EffectBlueprint.h"
#include "RuntimeEffect.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimulationControl.h"
#include <algorithm>

namespace Moho {
float EffectLOD(const draw::Camera& camera,gpg::Vector3 position) {
    auto scale=camera.scaled;
    return scale.z*position.z+scale.y*position.y+scale.x*position.x+scale.w;
}

bool EffectVisibility::InSight(const Sim& sim,gpg::Vector3 start,const gpg::Vector3* end) {
    auto i=sim.mPreviousFocusArmy;
    auto* army=i<sim.mArmies.size() ? sim.mArmies[i]:nullptr;
    auto* recon=army ? army->GetRecon():nullptr;
    if (!recon) return true;
    auto tick=unsigned(sim.mTick);
    if (!firstTick) firstTick=tick;
    else if ((tick-firstTick)%5) return visible;
    visible=recon->Visibility(start,8) || (end && recon->Visibility(*end,8));
    return visible;
}

namespace {
bool InFrustum(const draw::Camera& camera,gpg::Vector3 start,gpg::Vector3 end) {
    auto center=(start+end)*.5f;
    auto half=end-center;
    float distance=half.x*half.x+half.z*half.z+half.y*half.y;
    return draw::Visible(camera.world,gpg::Sphere{center,float(draw::Sqrt(distance))});
}

gpg::Vector3 TrailPosition(const CEfxTrailEmitter& trail) {
    gpg::Matrix4 matrix;
    trail.Sample(matrix,0,0);
    const auto& r=matrix.row;
    const auto p=trail.Vector(0);
    gpg::Vector3 position;
    for (unsigned i=0;i<3;++i)
        position[i]=r[2][i]*p.z+r[1][i]*p.y+r[0][i]*p.x+r[3][i];
    return position;
}
} // namespace

bool CEfxBeam::Visible(const draw::Camera& camera) {                            // 0x736ee0
    auto first=mAttached ? mBeam.start[0].position:mBeam.offset[0];
    auto last=mAttached ? mBeam.end[0].position:mBeam.offset[1];
    auto limit=Parameter(20);
    if (limit>0 && std::min(EffectLOD(camera,first),EffectLOD(camera,last))>limit)
        return mVisibility.Rejected();
    if (mAttached) {
        if (!InFrustum(camera,first,last) &&
            !InFrustum(camera,mBeam.start[1].position,mBeam.end[1].position))
            return mVisibility.Rejected();
    } else if (!draw::Visible(camera.world,gpg::Sphere{first,15}) &&
               !draw::Visible(camera.world,gpg::Sphere{last,15})) return mVisibility.Rejected();

    // The visibility probe uses the first source pose even on an unattached beam.
    const auto start=mBeam.start[0].position;
    const auto end=mBeam.separateEnd ? mBeam.end[0].position:start+mBeam.offset[1]; // 0x736e60
    return mVisibility.InSight(Owner().GetSim(),start,&end);
}

bool CEfxTrailEmitter::Visible(const draw::Camera& camera) {                   // 0x756e60
    if (!mBlueprint) return false;
    const auto position=TrailPosition(*this);
    auto limit=mBlueprint->mLODCutoff;
    if ((limit>0 && EffectLOD(camera,position)>limit) ||
        !draw::Visible(camera.world,gpg::Sphere{position,5})) return mVisibility.Rejected();
    return mVisibility.InSight(Owner().GetSim(),position);
}

bool CEfxTrailEmitter::CanEmit() {                                            // 0x757040
    if (!mBlueprint) return false;
    if (!mBlueprint->mEmitIfVisible) return true;
    const auto& state=Owner().GetSim().mControl;
    if (state) {
        for (const auto& camera:state->mCameras) {
            if (!Visible(camera)) continue;
            if (!mAttached || !(mBlueprint->mLODCutoff>0) ||
                EffectLOD(camera,TrailPosition(*this))<=mBlueprint->mLODCutoff) return true; // 0x756d50
        }
    }
    ++mPending;
    return false;
}
} // namespace Moho
