#include "UnitWeapon.h"
#include "BlueprintType.h"
#include "RWeakPtrType.h"
#include "CommandCosts.h"
#include "Unit.h"
#include "WeaponBlueprint.h"

namespace Moho {
bool UnitWeapon::HasAmmo() const {
    if (!mBlueprint || !mUnit) return false;
    if (!mBlueprint->mRequiresAmmo || !mUnit->mSiloBuild) return true;
    int slot=mBlueprint->mNukeWeapon ? 2 : mBlueprint->mAntiNukeWeapon ? 1 : 0;
    return mUnit->mSiloBuild->Ammo(slot)!=0;
}

gpg::RType* UnitWeapon::GetClass() const { return gpg::RTYPE_Of<UnitWeapon>(); }
gpg::RRef UnitWeapon::GetDerivedObjectRef() { return {this,GetClass()}; }

void UnitWeapon::RegisterReflection() {
    CScriptEvent::RegisterReflection();
    static BlueprintType<UnitWeapon> type("UnitWeapon",".?AVUnitWeapon@Moho@@",
        [](auto& t) { t.template Base<CScriptEvent>(); });                    // 0x7e8300
}

void UnitWeapon::RegisterWeakReflection() {
    RegisterReflection();
    static RWeakPtrType<UnitWeapon> weak(".?AV?$WeakPtr@VUnitWeapon@Moho@@@Moho@@");
}
} // namespace Moho
