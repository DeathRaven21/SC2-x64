#include "AiTransportImpl.h"
#include "CommandPath.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "LuaVectors.h"
#include "SimSpawn.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <cmath>

namespace Moho {
void CAiTransportImpl::SetLinkedUnit(Unit* u) {
    mLinkedUnit.Set(u);
}

void CAiTransportImpl::DestroyBeacon() {
    auto* other=mLinkedUnit.Get();
    if (!other || other->IsDead() || other->IsDestroyed() || IsTerminus()) return;
    MarkDestroyed(*other);
    mLinkedUnit.Set(nullptr);
    mUnit->mVariable.mUnknown18&=~4;
}

bool CAiTransportImpl::Teleport(gpg::Vector3 destination) {
    auto p=mUnit->GetPosition();
    float dx=p.x-destination.x,dz=p.z-destination.z;
    float distance=float(std::sqrt(double(dz*dz+dx*dx)));
    if (distance>mUnit->GetUnitBlueprint()->mAI.mBeaconRange) return false;
    // The original truncates before checking for negative coordinates.
    // CVTTSS2SI maps non-finite and overflowing positive inputs to INT_MIN.
    if (!(destination.x>-1.f && destination.x<0x1p31f &&
          destination.z>-1.f && destination.z<0x1p31f)) return false;
    auto& sim=*mUnit->mSim;
    if (!PathAllowed(sim,int(destination.x),int(destination.z),PMT_Land_Medium,0xfe)) return false;
    if (sim.mLua) CallEntityMethod(*mUnit,"OnSetTeleportDest",SCR_VectorObject(sim.mLua,destination));
    destination.y=float(sim.mMap->TerrainHeight(destination.x,destination.z));
    DestroyBeacon();
    const auto& name=mUnit->GetUnitBlueprint()->mAI.mBeaconName;
    if (name.empty()) return true;
    auto* bp=sim.mRules->FindUnit(RResId(name.c_str()));
    if (!bp) return true;
    if (!sim.mSpawn || !mUnit->mArmy) throw std::logic_error("teleport beacon requires an army and spawn service");
    VTransform pose{{1,0,0,0},destination};
    auto* beacon=sim.mSpawn->ConstructUnit(SUnitCreationData(*mUnit->mArmy,*bp,pose,0,mUnit,true));
    if (!beacon || !beacon->mTransport) throw std::logic_error("invalid teleport beacon");
    SetLinkedUnit(beacon);
    beacon->mTransport->SetLinkedUnit(mUnit);
    mUnit->mVariable.mUnknown18|=4;
    return true;
}
} // namespace Moho
