#include "UnitComponents.h"
#include "CommandTaskActions.h"
#include "EntityKill.h"
#include "EntitySpatial.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitNavigation.h"

namespace Moho {
void ResurrectEntity(Entity& entity,float fraction) {
    if (!entity.mVariable.mUnknown115 || entity.mUnknown1A1) return;
    entity.SetHealth(entity.mVariable.mUnknown1C[1]*fraction);
    if (entity.mSpatial && entity.mSpatial->entry) entity.ResetCollision();
    entity.mVariable.mUnknown115=false;
    entity.mVariable.mUnknown116=true;
}

void CommandTaskActions::Resurrect(Unit& u,Entity* instigator,const char* reason,float fraction) {
    if (!u.IsDead()) return;
    ResurrectEntity(u,fraction);
    const auto& bp=*u.GetUnitBlueprint();
    // Only a unit with existing motion registers a replacement agent.
    // This happens before the old motion object is released.
    RegisterUnitNavigation(u);
    InstallUnitQueues(u);
    if (u.HasCategory("SILO")) InstallUnitSilo(u);
    if (!bp.mEconomy.mBuildableCategory.empty() || u.HasCategory("REBUILDER") || u.HasCategory("CAPTURE"))
        InstallUnitBuilder(u);
    auto type=bp.mPhysics.mMotionType;
    if (type!=RULEUMT_None) u.mUnitVariable.mMovement=type;
    InstallUnitMotion(u,type);
    if ((unsigned(u.GetAttributes().mCommandCaps)&0x100) || u.HasCategory("PODSTAGINGPLATFORM"))
        InstallUnitTransport(u);
    InstallUnitWeapons(u,true);
    InstallUnitDispatchers(u);
    if (u.mUnitAnimation) CostumeAnimation(*u.mUnitAnimation,"Resurrection",-1,nullptr,-1);
    EntityKillMethod(u,"OnResurrected",instigator,reason,&fraction);
}
} // namespace Moho
