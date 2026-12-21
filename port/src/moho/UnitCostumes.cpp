#include "UnitCostumes.h"
#include "CostumeBlueprint.h"
#include "GameRules.h"
#include "Unit.h"
#include <algorithm>

namespace Moho {
void UnitCostumes::Initialize(const std::vector<std::string>& names,
                              const std::vector<std::string>& categories) {
    auto* rules=mUnit.mSim->mRules;
    for (auto& name:names)
        if (auto* set=rules->FindCostumeSet(RResId(name.c_str()))) Add(*set,UCL_Default);
    mDefaultCategories.insert(categories.begin(),categories.end());
}

bool UnitCostumes::CanUse(const REntityCostumeSetEntryBlueprint& entry) const {
    for (auto& name:entry.mRequiredUnitCategories)
        if (!mUnit.HasCategory(name.c_str())) return false;
    for (auto& name:entry.mDisallowedUnitCategories)
        if (mUnit.HasCategory(name.c_str())) return false;
    return true;
}

bool UnitCostumes::CanUse(const Set& set) const {
    for (auto& entry:set.mCostumes)
        if (CanUse(entry)) return true;
    return false;
}

void UnitCostumes::Add(const Set& set,EUnitCostumeLayer layer) {
    for (auto& entry:set.mCostumes) {
        if (!CanUse(entry)) continue;
        auto* costume=mUnit.mSim->mRules->FindCostume(RResId(entry.mCostumeName.c_str()));
        // Both outcomes of the pointer scan at 0x7afb50 lead to insertion.
        // Repeated sets therefore stack, and Remove erases one match per entry.
        if (costume) mLayers.at(layer).push_back(costume);
    }
}

void UnitCostumes::Remove(const Set& set,EUnitCostumeLayer layer) {
    for (auto& entry:set.mCostumes) {
        auto* costume=mUnit.mSim->mRules->FindCostume(RResId(entry.mCostumeName.c_str()));
        if (costume) Remove(costume,layer);
    }
}

bool UnitCostumes::Contains(Costume* costume,EUnitCostumeLayer layer) const {
    const auto& v=mLayers.at(layer);
    return std::find(v.begin(),v.end(),costume)!=v.end();
}

bool UnitCostumes::Remove(Costume* costume,EUnitCostumeLayer layer) {
    auto& v=mLayers.at(layer);
    auto it=std::find(v.begin(),v.end(),costume);
    if (it==v.end()) return false;
    v.erase(it);
    return true;
}

bool UnitCostumes::HasCategory(const std::string& category) const {
    return mCategories.find(category)!=mCategories.end();
}

UnitCostumes::Costume* UnitCostumes::FindDefault(const std::string& category) const {
    for (auto* item:mLayers[UCL_Default])
        if (item->HasCategory(category)) return item;
    return nullptr;
}

UnitCostumes::Costume* UnitCostumes::MeshSource() const {
    for (auto layer:{UCL_Dynamic,UCL_Default})
        for (auto* item:mLayers[layer])
            if (!item->mEntityMesh.empty()) return item;
    return nullptr;
}
} // namespace Moho
