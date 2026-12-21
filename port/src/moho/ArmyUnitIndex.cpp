#include "SimArmy.h"
#include "CAiBrain.h"
#include "EntityScript.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include "InfluenceMap.h"
#include <algorithm>

namespace Moho {
namespace {
UnitSet* FindUnitSet(SimArmy& army,Unit& unit) {
    auto* bp=unit.GetUnitBlueprint();
    if (!bp) return nullptr;
    auto index=unsigned(bp->mBlueprintOrdinal)-army.mFirstUnitOrdinal;
    return index<army.mUnitSets.size() ? &army.mUnitSets[index] : nullptr;
}
} // namespace

void SimArmy::UnitAdded(Unit& unit) {
    if (auto* set=FindUnitSet(*this,unit)) set->Insert(&unit);
    if (auto* brain=GetBrain()) CallEntityMethod(*brain,"UnitAddedToArmy",&unit);
}

void SimArmy::RestoreUnitLinks(Unit& unit) {
    // The army restores its own sets and influence map. Reconnect the
    // lifecycle flags used when a loaded unit subsequently leaves them.
    // UnitAdded delivers a creation event and cannot be replayed here.
    auto* state=unit.mLifecycle.get();
    if (!state || !state->mCounted || unit.mArmy!=this) return;
    auto* set=FindUnitSet(*this,unit);
    state->mIndexed=set && std::find(set->mMembers.begin(),set->mMembers.end(),&unit)!=set->mMembers.end();
    state->mInfluence=mInfluenceMap && mInfluenceMap->mLocations.count(unit.GetId().value)!=0;
}

void SimArmy::UnitRemoved(Unit& unit) {
    if (auto* set=FindUnitSet(*this,unit)) set->Erase(&unit);
}
} // namespace Moho
