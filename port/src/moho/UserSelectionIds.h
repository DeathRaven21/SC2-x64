#pragma once
#include "UserOrder.h"

namespace Moho {
// Snapshot the IDs before resolving simulation entities. Walking this
// selection also removes expired weak links and ignores non-unit entries.
inline std::vector<EntId> SelectedUnitIds(SimConsoleContext& view) {           // 0xa8c1f0
    std::vector<EntId> ids;
    for (auto it=view.selected.begin();it!=view.selected.end();) {
        auto* entity=it->second.Get();
        if (!entity) {
            it=view.selected.erase(it);
            continue;
        }
        if (dynamic_cast<UserUnit*>(entity)) ids.push_back(entity->mId);
        ++it;
    }
    return ids;
}
} // namespace Moho
