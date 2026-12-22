#include "BuildTemplate.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"

namespace Moho {
void BuildTemplate::GenerateFromSelection(UserOrderContext& orders) {
    auto selected=orders.Selected();
    float x0=10000,z0=10000,x1=-10000,z1=-10000;
    bool started=false;
    for (auto& link:selected) {
        auto* unit=dynamic_cast<UserUnit*>(link.second.Get());
        if (!unit || unit->mDead || !unit->mBlueprint) continue;
        const auto& data=unit->mUnitVariable;
        if (data.mMovement>=RULEUMT_Land && data.mMovement<=RULEUMT_AmphibiousFloating)
            continue;
        auto* bp=unit->mBlueprint->AsUnit();
        if (!bp) continue;
        // An empty or entirely mobile selection leaves the old template intact.
        if (!started) {
            ClearTemplate();
            started=true;
        }
        auto p=unit->mPosition;
        Add({{p.x,0,p.z},unsigned(data.mUnknown04[0]),bp->mBlueprintId});
        const auto bounds=bp->SkirtBounds({p.x,p.z});
        if (!(bounds.x0>x0)) x0=bounds.x0;
        if (!(bounds.y0>z0)) z0=bounds.y0;
        if (bounds.x1>x1) x1=bounds.x1;
        if (bounds.y1>z1) z1=bounds.y1;
    }
    if (!started) return;
    SortTemplate(mTemplate);
    mWidth=x1-x0;
    mHeight=z1-z0;
    const auto origin=mTemplate[0].offset;
    for (auto& entry:mTemplate) entry.offset=entry.offset-origin;
}
} // namespace Moho
