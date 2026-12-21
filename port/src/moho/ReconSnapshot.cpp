#include "AiReconDB.h"
#include "ReconBlip.h"
#include "SimArmy.h"
#include "../gpg/FloatMath.h"

namespace Moho {

void ReconBlip::RefreshIntel(const CAiReconDBImpl& db,const Unit& unit) {       // 0x67eb40
    if (IsFake()) return;
    auto& out=mPerArmy.at(db.mArmy->mConstant.mIndex);
    if (out.mFlags&RECON_LOSNow) {
        const auto& data=unit.mVariable;
        out.mMesh=data.mMesh;
        out.mScmResource=data.mScmResource;                                   // 0x67a4c0
        if (auto* actor=unit.mActor.get()) {
            out.mPoses[0]=actor->mPrevious;
            out.mPoses[1]=actor->mPose;
        } else {
            out.mPoses[0].reset();
            out.mPoses[1].reset();
        }
        out.mHealth=gpg::LoadX87(data.mUnknown1C[0]);
        out.mMaxHealth=gpg::LoadX87(data.mUnknown1C[1]);
        out.mBuildProgress=gpg::LoadX87(data.mUnknown64);
    } else if (unit.HasUnitMotion()) {
        out.mMesh=nullptr;
    } else {
        out.mPoses[0]=out.mPoses[1];
    }
    if (out.mFlags&RECON_AnySense) out.mDead=unit.IsDead();
}

void CAiReconDBImpl::RefreshIntel() {                                          // 0x67e460
    for (const auto& entry:mBlips) {
        auto& blip=*entry.second;
        auto* source=blip.mSource.Get();
        if (source && !source->IsDestroyed()) blip.RefreshIntel(*this,*source);
    }
}
} // namespace Moho
