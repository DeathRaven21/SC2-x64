#include "UnitWarp.h"
#include "AiNavigator.h"
#include "NavigationAgent.h"
#include "Sim.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitLayer.h"
#include "UnitMotion.h"
#include "UnitTerrain.h"
#include "../gpg/FloatMath.h"

namespace Moho {
void WarpUnitToPose(Unit& unit,VTransform pose) {
    const auto layer=ResolveUnitLayer(unit,pose.position,LAYER_None);
    auto& p=pose.position;
    p.y=float(unit.mSim->mMap->UnitHeight(layer,p,unit.GetAttributes().mValues[1]));

    // Motion samples the old layer's surface before the new layer is installed.
    if (auto* motion=unit.mUnitMotion) {
        motion->Warp(pose);
        if (unit.mNavigator) unit.mNavigator->AbortMove(true);
    } else unit.SetPose(pose);

    if (unit.mNavigationAgent) {
        unit.mNavigationAgent->SetPosition({p.x,p.y,gpg::LoadX87(p.z)},true);
        const auto& q=pose.rotation;
        unit.mNavigationAgent->SetFacing({(q.z*q.x+q.y*q.w)*2.f,
                                          1.f-(q.y*q.y+q.x*q.x)*2.f});
    }
    ChangeUnitLayer(unit,layer);
    UpdateUnitTerrain(unit,p);
}
} // namespace Moho
