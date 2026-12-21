#include "ReconBlip.h"
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "../gpg/FloatMath.h"

namespace Moho {
void ReconBlip::SyncFromSource() {
    auto* unit=mSource.Get();
    if (!unit || unit->IsDestroyed()) return;
    const auto& v=unit->mVariable;
    auto pending=unit->mPendingCoords;
    pending.position=mOffset+pending.position;
    SetPending(pending,unit->mPendingScale);
    mVariable.mTransform28=VTransform::Load(v.mTransform28);
    mVariable.mTransform28.position=mOffset+mVariable.mTransform28.position;
    mVariable.mUnknown60=gpg::LoadX87(v.mUnknown60);
    ChangeEntityLayer(*this,v.mLayer);
    if (mVariable.mStrategicIcon.get()!=v.mStrategicIcon.get())               // 0x67a5e0
        mVariable.mStrategicIcon=v.mStrategicIcon;
    mAttachedMobile=unit->mParent.Get() && unit->HasUnitMotion();
    const auto& a=unit->GetAttributes();
    mFlags754[1]=a.mUnknownB5;
    mFlags754[0]=a.mUnknownB4;
    mFlags754[2]=a.mUnknownB6;
    mUnitVariable.mFlags68[2]=mAttachedMobile;
    mUnitVariable.mAttributes.mUnknownB4=mFlags754[0];
    mUnitVariable.mAttributes.mUnknownB5=mFlags754[1];
    mUnitVariable.mAttributes.mUnknownB6=mFlags754[2];
    mVariable.mUnknown18=v.mUnknown18;
    mVariable.mOrnaments=v.mOrnaments;
    mVariable.mUserAnimations=v.mUserAnimations;
    mVariable.mUVManipulators=v.mUVManipulators;
    mVariable.mUnknown114=unit->IsBeingBuilt();
    mVariable.mUnknown110=v.mUnknown110;
}

void SyncReconBlips(Sim& sim) {
    if (!sim.mEntities) return;
    for (auto [id,entity]:sim.mEntities->Blips())
        if (auto* b=entity->AsBlip()) b->SyncFromSource();
}
} // namespace Moho
