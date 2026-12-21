#include "UnitWeapon.h"
#include "CommandCosts.h"
#include "GameRules.h"
#include "Unit.h"
#include "WeaponBlueprint.h"
#include "gpg/RVectorType.h"

namespace Moho {
// Only exact category names are looked up here. Expressions in the
// restriction fields take a separate path through ParseCategory.
void UnitWeapon::ResetTargetPriorities() {
    mTargetPriorities.clear();
    for (const auto& name:mBlueprint->mTargetPriorities)
        mTargetPriorities.push_back(mSim->mRules->LookupCategory(name.c_str()));
}

void UnitWeapon::SetProjectile(const std::string& name) {
    if (name.empty()) return;
    mProjectile=mSim->mRules->FindProjectile(RResId(name.c_str()));
    if (mUnit->mSiloBuild) mUnit->mSiloBuild->RefreshWeapons();
}

void WEAPONPRIORITY_RegisterReflection() {
    ENTITYCATEGORY_RegisterReflection();
    gpg::RTYPE_RegisterVector<EntityCategory>(
        ".?AV?$vector@V?$BVSet@PBVRBlueprint@Moho@@UEntityCategoryHelper@2@@Moho@@"
        "V?$allocator@V?$BVSet@PBVRBlueprint@Moho@@UEntityCategoryHelper@2@@Moho@@@std@@@std@@");
}
} // namespace Moho
