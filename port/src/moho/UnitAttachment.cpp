#include "UnitAttachment.h"
#include "NavigationIndex.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"
#include "UnitTerrain.h"

namespace Moho {
void CUnitMotion::Detach(Entity& parent,bool grounded,bool preserve) {
    auto [w,x,y,z]=parent.mVariable.mTransform28.rotation;
    gpg::Vector3 forward{(w*y+z*x)*2.f,(z*y-w*x)*2.f,1.f-(y*y+x*x)*2.f};
    SetDestination(mUnit->GetPosition()-forward,{},LAYER_None);
    SetMotionState(!mUnit->GetUnitBlueprint()->mAir.mCanFly && !grounded ?
                   MotionState::Ballistic : MotionState::None);
    if (!grounded) ChangeUnitLayer(*mUnit,LAYER_Air);
    if (!preserve) mUnknown90=true;
}

bool AttachUnit(Unit& child,Entity& parent,int parentBone,int childBone,
                const VTransform& offset) {
    if (!AttachEntity(child,parent,parentBone,childBone,offset)) return false;
    if (child.mUnitMotion) {
        child.mUnitMotion->Attach();
        child.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Attached;
        if (auto* agent=child.mNavigationAgent) NavigationPlanner::Unregister(*agent);
    }
    child.mTransportLoad=-1;
    return true;
}

bool DetachUnit(Unit& child,Entity& parent,bool grounded,bool preserve) {
    if (!DetachEntity(child,parent)) return false;
    if (auto* motion=child.mUnitMotion) {
        motion->Detach(parent,grounded,preserve);
        child.mUnitVariable.mUnknown20&=~(1LL<<UNITSTATE_Attached);
        if (auto* agent=child.mNavigationAgent) {
            RefreshNavigationLayer(child);
            agent->SetPosition(child.GetPosition(),true);
            auto [w,x,y,z]=child.GetTransform().rotation;
            agent->SetFacing({(z*x+w*y)*2.f,1.f-(y*y+x*x)*2.f});
        }
    }
    child.mTransportLoad=-1;
    child.mUnit77C.Set(nullptr);
    return true;
}
} // namespace Moho
