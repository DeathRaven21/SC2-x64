#include "UnitGifts.h"
#include "GameRules.h"
#include "Sim.h"
#include "SimSpawn.h"
#include "Unit.h"
#include "UnitConstruction.h"
#include <stdexcept>

namespace Moho {
void GiveUnitUpgrades(Unit& source,Unit& recipient) {
    ScopedWeakPtr<Unit> from(&source),to(&recipient);
    auto& upgrades=source.mUnitVariable.mUpgrades;
    for (unsigned i=0;i<upgrades.size();++i) {
        if (!upgrades[i].mUnknown00) continue;
        const auto& name=upgrades[i].mName;
        recipient.SetUpgrade(name,true);
        auto* bp=source.mSim->mRules->FindUnit(RResId(name.c_str()));
        if (!bp || !recipient.mSim->mSpawn)
            throw std::logic_error("unit upgrade requires a blueprint and spawn service");
        const SUnitCreationData data(*recipient.mArmy,*bp,recipient.GetTransform(),
                                     int(recipient.mVariable.mLayer),&recipient,true);
        ScopedWeakPtr<Unit> spawned(recipient.mSim->mSpawn->CreateUnit(data));
        if (!to.Get()) return;
        NotifyBuildUnit(recipient,"OnGiveUnitUpgrade",spawned.Get());
        if (!to.Get()) return;
        // The original dereferences a null return here if the cap was hit.
        if (auto* unit=spawned.Get())
            NotifyBuildUnit(*unit,"OnStopBeingBuilt",&recipient,LayerName(recipient.mVariable.mLayer));
        if (!from.Get() || !to.Get()) return;
    }
}
} // namespace Moho
