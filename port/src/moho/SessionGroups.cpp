#include "SessionGroups.h"
#include "UserUnit.h"

namespace Moho {
std::shared_ptr<SSessionSaveData> CaptureSessionGroups(const UserEntityMap& entities) {
    auto saved=std::make_shared<SSessionSaveData>();
    for (auto& [id,entity]:entities) {
        auto* unit=dynamic_cast<UserUnit*>(entity);
        if (!unit) continue;
        for (const auto& name:unit->mSelectionSets) saved->mSelectionSets.emplace(id,name);
    }
    saved->mVersion2=true;
    return saved;
}

void RestoreSessionGroups(UserOrderContext& orders,std::shared_ptr<SSessionSaveData>& saved) {
    if (!saved) return;
    // The view consumes the record only after a Lua state is available.
    // Its original shared pointer owns the record at +0x558, with the
    // multimap as its first member. Preserve sharing with other readers.
    std::shared_ptr<SavedSelectionSets> groups(saved,&saved->mSelectionSets);
    RestoreSelectionSets(orders,groups);
    if (!groups) saved.reset();
}
} // namespace Moho
