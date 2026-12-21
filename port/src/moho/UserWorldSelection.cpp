#include "UserWorldInput.h"
#include "ArmyVariableData.h"
#include "SpatialTree.h"
#include "gpg/Log.h"

namespace Moho {
UserSelection UserWorldInput::CurrentSelection() const {
    UserSelection current;
    for (const auto& [index,ref]:mOrders.view.selected)
        if (auto* entity=ref.Get()) current.try_emplace(entity,entity);
    return current;
}

std::vector<UserEntity*> UserWorldInput::SelectionCandidates(bool inView) const {
    if (inView && selection.visibleEntities) return selection.visibleEntities();
    if (!selection.scene) return {};
    gpg::fastvector_n<void*,100> hits;
    selection.scene->Query(0x100,hits);
    std::vector<UserEntity*> result;
    result.reserve(hits.size());
    for (void* hit:hits) result.push_back(static_cast<UserEntity*>(hit));
    return result;
}

void UserWorldInput::ExpandCurrentSelection() {
    if (!selection.visibleEntities && !selection.camera && !camera) return;
    auto candidates=SelectionCandidates(mServices.controller);
    auto current=CurrentSelection();
    auto expanded=current;
    for (auto* entity:candidates) {
        auto* u=dynamic_cast<UserUnit*>(entity);
        if (!u || u->mDead || !CanSelect(u) || u->HasCategory(mOrders.rules,"WALL")) continue;
        for (const auto& [hit,ref]:current) if (u->mBlueprint==hit->mBlueprint) {
            if (!u->HasState(UNITSTATE_BeingUpgraded) && !u->mBeingBuilt)
                expanded.try_emplace(u,u);
            break;
        }
    }
    mOrders.Select(expanded,true);
}

bool UserWorldInput::CanFocusArmy(int index) const {
    const auto& armies=mOrders.armies;
    if (index< -1 || index>=int(armies.size())) return false;
    const auto client=mOrders.commands.mSource;
    if (client==0xff || selection.debugAllowed || selection.allowFocusChange) return true;
    if (index>=0 && armies[index] && armies[index]->mSetC0.Contains(client)) return true;
    if (!selection.allowAfterDefeat) return false;
    for (auto* army:armies)
        if (army && army->mSetC0.Contains(client) && !army->mUnknown160) return false;
    return true;
}

void UserWorldInput::RequestFocusArmy(int index) {
    if (index< -1 || index>=int(mOrders.armies.size())) {
        gpg::LOG_Printf("CWldSession::RequestFocusArmy(): invalid army index %d.  Must be between -1 and %d inclusive",
                        index,int(mOrders.armies.size())-1);
        return;
    }
    if (CanFocusArmy(index)) mOrders.driver.SetFocusArmy(index);
}

bool UserWorldInput::CanSelect(const UserEntity* entity) const {
    if (auto* u=dynamic_cast<const UserUnit*>(entity))
        if (u->IsSelectable(mOrders.rules) && mView.MatchesArmy(*entity)) return true;
    return WorldSelection::SelectAnything && selection.debugAllowed;
}

void UserWorldInput::Click(unsigned modifiers) {
    auto target=mOrders.cursorTarget;
    auto* hit=target.Get();
    const bool shift=modifiers&1,control=modifiers&2;
    if (WorldSelection::DebugAltClick && (modifiers&4) && hit) {
        unsigned army=(hit->mId.value>>20)&255;
        if (army>=mOrders.armies.size() || !mOrders.armies[army]) return;
        if (!mView.MatchesArmy(*hit)) {
            mOrders.Select({},true);
            RequestFocusArmy(int(army));
            return;
        }
    }
    UserSelection next;
    if (!CanSelect(hit)) {
        if (shift || control) return;
    } else if (!control || !hit) {
        if (shift) next=CurrentSelection();
        if (hit && !next.try_emplace(hit,hit).second) next.erase(hit);
    } else {
        auto current=CurrentSelection();
        if (shift && current.count(hit)) {
            for (const auto& [entity,ref]:current)
                if (entity->mBlueprint!=hit->mBlueprint) next.emplace(entity,ref);
        } else {
            if (shift) next=std::move(current);
            if (!selection.scene) throw std::logic_error("player scene missing for control-click");
            gpg::fastvector_n<void*,100> candidates;
            selection.scene->Query(0x100,candidates);
            // Unlike the double-click path, this considers offscreen units
            // and does not repeat the hit's selectability check.
            if (dynamic_cast<UserUnit*>(hit)) for (void* candidate:candidates) {
                auto* u=dynamic_cast<UserUnit*>(static_cast<UserEntity*>(candidate));
                if (u && !u->mBeingBuilt && !u->mDead && mView.MatchesArmy(*u) &&
                    u->mBlueprint==hit->mBlueprint)
                    next.try_emplace(u,u);
            }
        }
    }
    mOrders.Select(next,true);
}

void UserWorldInput::DoubleClick(unsigned modifiers) {
    auto* hit=dynamic_cast<UserUnit*>(mOrders.cursorTarget.Get());
    if (!hit || hit->HasCategory(mOrders.rules,"WALL") || !mView.MatchesArmy(*hit)) return;
    const bool clickFirst=modifiers&0x200;
    if (clickFirst) Click(modifiers);
    auto current=CurrentSelection();
    if (current.empty()) SelectVisible(*hit,true,true);
    else if (clickFirst) SelectVisible(*hit,false,!current.count(hit));
    else SelectVisible(*hit,!(modifiers&1),true);
}

void UserWorldInput::SelectVisible(UserUnit& hit,bool replace,bool add) {
    if (!selection.visibleEntities) return;
    UserSelection similar;
    for (auto* entity:selection.visibleEntities()) {
        auto* u=dynamic_cast<UserUnit*>(entity);
        if (!u || u==&hit || u->mDead || u->mBeingBuilt || !CanSelect(u) ||
            u->HasState(UNITSTATE_BeingUpgraded) || u->mBlueprint!=hit.mBlueprint) continue;
        similar.try_emplace(u,u);
    }
    auto next=replace ? UserSelection{} : CurrentSelection();
    if (replace || add) {
        next.insert(similar.begin(),similar.end());
        next.try_emplace(&hit,&hit);
    } else {
        next.erase(&hit);
        for (const auto& [unit,ref]:similar) next.erase(unit);
    }
    mOrders.Select(next,true);
}
} // namespace Moho
