#include "UserOrder.h"
#include "UnitBlueprint.h"

namespace Moho {
namespace {
void Deselect(UserOrderContext& orders,UserUnit& unit) {                       // 0xab6cd0
    UserSelection selected;
    for (const auto& member:orders.view.selected)
        if (auto* entity=member.second.Get()) selected.try_emplace(entity,entity);
    if (selected.erase(&unit)) orders.Select(selected);
}
}

void UserUnit::Apply(UserOrderContext& orders,const SSTIUnitVariableData& data,unsigned flags) {
    const bool wasAttached=mUnitVariable.mFlags68[2];
    mUnitVariable=data;
    mFlags698=flags;

    auto& bits=mUnitVariable.mFlags68;
    if (!wasAttached && bits[2]) {
        Deselect(orders,*this);
        mFlag220=bits[8];
        mFlag221=bits[3];
    }
    if (bits[4]) {
        mFlag221=bits[3];
        bits[4]=false;
    }
    if (bits[9]) {
        mFlag220=bits[8];
        bits[9]=false;
    }
    mPoses=mUnitVariable.mPoses;

    const unsigned id=mUnitVariable.mUnknown00.value;
    if ((id&0xf0000000u)==0xf0000000u) mBuilder.Set(nullptr);
    else if (!mBuilder.Get() || mBuilder.Get()->mId.value!=id) {
        auto it=orders.entities.find(id);
        auto* unit=it==orders.entities.end() ? nullptr : dynamic_cast<UserUnit*>(it->second);
        mBuilder.Set(unit);                                                   // 0xabdb80
        if (unit && unit->HasCategory(orders.rules,"FACTORY")) {
            const auto* bp=dynamic_cast<RUnitBlueprint*>(unit->mBlueprint);
            if (bp && !bp->mGeneral.mSelectionIgnoreChildren)
                InheritSelectionSets(unit,orders.view.lua);
        }
    }

    if (bits[10]) {
        const auto& ids=mUnitVariable.mLocalIds;
        if (mQueue) mQueue->Apply(ids[0]);
        if (mFactoryQueue) mFactoryQueue->Apply(ids[2]);
        if (mAlternateQueue) mAlternateQueue->Apply(ids[1]);
    }
}

} // namespace Moho
