#include "UnitGuard.h"
#include "AiAttacker.h"
#include "AiReconDB.h"
#include "BuildOccupancy.h"
#include "DrawMath.h"
#include "EntityIntel.h"
#include "EntitySpatial.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
void UnitGuardState::Refresh(Unit& unit) {
    float radius=unit.GetUnitBlueprint()->mAI.mGuardScanRadius;
    if (unit.mAttacker) {
        auto r=unit.mAttacker->TrackingRadius();
        if (r>radius) radius=r;
    }
    auto& army=*unit.mArmy;
    auto start=army.GetStartPosition();
    float x=start.x+army.mVariable.mPoint174.x,z=start.y+army.mVariable.mPoint174.y;
    auto* recon=army.GetRecon();
    gpg::fastvector_n<SpatialHit,20> hits;
    unit.mSim->mOccupancy->QueryRadius(unit.GetPosition(),radius,0x100,hits);
    targets.ResetStorage();
    auto append=[&](Entity* entity) {
        ScopedWeakPtr<Entity> weak(entity);
        targets.InsertRange(targets.end(),&weak,&weak+1);
    };
    for (const auto& hit:hits) {
        auto* e=hit.entity;
        if (!e || e->mVariable.mUnknown115 || e->mUnknown1A1) continue;
        auto* other=e->AsUnit();
        if (!other || army.IsAlly(e->ArmyIndex()) || !recon || !recon->FindBlip(other)) continue;
        if (army.GetNoRushTicks()>0) {
            auto p=e->mVariable.mTransform28.position;
            float dx=x-p.x,dz=z-p.z;
            if (draw::Sqrt(dz*dz+dx*dx)>army.mVariable.mUnknown170) continue;
        }
        append(e);
        auto* intel=e->mSpatial ? e->mSpatial->intel:nullptr;
        if (intel && intel->Enabled(INTEL_Jammer)) {
            auto extra=recon->BlipsFor(other);
            for (auto* blip:extra.mMembers) append(blip);
        }
    }
    scanTick=unit.mSim->mTick;
}

const UnitGuardState::Targets& UnitGuardState::Candidates(Unit& unit,unsigned interval) {
    if (unsigned(unit.mSim->mTick)-unsigned(scanTick)>=interval) Refresh(unit);
    return targets;
}
} // namespace Moho
