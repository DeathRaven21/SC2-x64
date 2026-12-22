#include "UserCommandMode.h"
#include "UserSelectionInsert.h"

namespace Moho {
namespace {
UserSelection Gather(SimConsoleContext& view,bool unitsOnly) {
    auto& records=view.selected;
    UserSelection selection;
    for (auto it=records.begin();it!=records.end();) {
        if (auto* entity=it->second.Get()) {
            if (!unitsOnly || dynamic_cast<UserUnit*>(entity)) InsertUserSelection(selection,entity,entity);
            ++it;
        } else it=records.erase(it);
    }
    return selection;
}

void Replace(UserSelection& destination,const UserSelection& source) {
    if (&destination==&source) return;
    // Release every old link first, even for entities present in both
    // sets. The copy reattaches those links at the head of each chain.
    destination.clear();
    destination=source;
}
} // namespace

void UserOrderContext::SetBuilders(const UserSelection& source) {
    Replace(builders,source);
}

void UserOrderContext::SetHighlighted(const UserSelection& source) {
    Replace(highlighted,source);
}

UserSelection SelectedUserUnits(SimConsoleContext& view) {
    return Gather(view,true);
}

UserSelection UserOrderContext::Selected() {
    return SelectedUserUnits(view);
}

UserUnit* UserOrderContext::SelectableUnit(UserUnit& unit) const {
    if (unit.mDead) return nullptr;
    if (unit.IsSelectable(rules)) return &unit;
    auto it=entities.find(unit.mAttachedTo.value);                              // 0xa5e2a0
    if (it==entities.end()) return nullptr;
    auto* parent=dynamic_cast<UserUnit*>(it->second);
    return parent && parent->IsSelectable(rules) && parent->HasCategory(rules,"TRANSPORTATION")
        ?parent:nullptr;
}

void UserOrderContext::RefreshSelection() {
    // The original set iterator unlinks expired weak entries as it counts.
    // A marked entity also forces a notification when membership is stable.
    UserSelection next;
    bool notify=false;
    for (auto it=view.selected.begin();it!=view.selected.end();) {
        auto* entity=it->second.Get();
        if (!entity) {
            it=view.selected.erase(it);
            continue;
        }
        ++it;
        if (entity->Flag15E()) notify=true;
        if (entity->mDead) continue;
        auto* unit=entity->ToUserUnit();
        if (unit && !unit->IsSelectable(rules)) continue;
        InsertUserSelection(next,entity,entity);
    }
    auto count=view.selected.size();
    if (notify || count<selectionCount || next.size()<count) Select(next,false);
}

void UserOrderContext::Select(const UserSelection& next,bool endMode) {
    auto previous=Gather(view,false);
    UserSelection added,removed;
    for (auto& entry:next) {
        auto* entity=entry.second.Get();
        if (entity && !previous.count(entity)) InsertUserSelection(added,entity,entity);
    }
    for (auto& entry:previous)
        if (!next.count(entry.first)) removed.insert(entry);
    bool changed=!added.empty() || !removed.empty();

    // Observers see the prior view even if no entries changed. A listener
    // can remove itself or another listener before the next notification.
    selectionChanged.Notify({previous,next,added,removed});                   // 0xa8f3d0
    view.selected.clear();
    unsigned index=0;
    for (auto& entry:next)
        if (auto* entity=entry.second.Get()) view.selected.try_emplace(index++,entity);
    selectionCount=index;
    if (!changed) return;

    BVIntSet ids;
    for (auto& entry:view.selected)
        if (auto* unit=dynamic_cast<UserUnit*>(entry.second.Get())) ids.Add(unit->mId.value);
    driver.SetSelection(ids);
    if (allowEndMode) endMode=allowEndMode(endMode);
    if (endMode) {
        if (endCommandMode) endCommandMode();
        else EndUserCommandMode(view.lua);
    }
}
} // namespace Moho
