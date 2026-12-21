#include "SimArmy.h"
#include "CommandQueue.h"
#include "GameRules.h"
#include "Unit.h"
#include "../gpg/FloatMath.h"

namespace Moho {
bool Unit::IsIdle() const {
    return !mCommandQueue || !mCommandQueue->Front();
}

void SimArmy::SetStartPosition(const Vector2f& pos) {
    mVariable.mPoint164={gpg::LoadX87(pos.x),gpg::LoadX87(pos.y)};
}

Vector2f SimArmy::GetStartPosition() const {
    const auto& pos=mVariable.mPoint164;
    return {gpg::LoadX87(pos.x),gpg::LoadX87(pos.y)};
}

UnitSet SimArmy::CollectUnits(const EntityCategory& category) const {
    UnitSet out;
    auto* rules=category.mHelper.mRules;
    if (!rules) return out;
    const auto& set=category.mSet;
    for (unsigned i=set.GetNext(~0u);i!=set.Max();i=set.GetNext(i)) {
        auto* bp=rules->AtOrdinal(int(i));
        if (!bp) continue;
        unsigned ordinal=unsigned(bp->mBlueprintOrdinal);
        if (ordinal<mFirstUnitOrdinal || ordinal>mLastUnitOrdinal) continue;
        auto index=ordinal-mFirstUnitOrdinal;
        if (index>=mUnitSets.size()) continue;
        for (auto* member:mUnitSets[index].mMembers)                           // 0x817b00
            if (member) out.Insert(static_cast<Unit*>(member));
    }
    return out;
}
} // namespace Moho
