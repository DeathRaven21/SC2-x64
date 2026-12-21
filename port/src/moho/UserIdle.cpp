#include "UserWorldInput.h"
#include "UserResearch.h"
#include <stdexcept>

namespace Moho {
namespace {
void MarkIdle(UserSelection& entries,UserUnit& unit,bool idle) {
    if (idle) entries.try_emplace(&unit,&unit);                                // 0xa900a0
    else entries.erase(&unit);                                                // 0xaa3dc0
}

UserSelection Snapshot(UserSelection& entries) {                               // 0xa2f910
    for (auto it=entries.begin();it!=entries.end();) {
        if (!it->second.Get()) it=entries.erase(it);
        else ++it;
    }
    return entries;
}

int Tier(const UserUnit& unit,const RRuleGameRules* rules) {
    if (unit.HasCategory(rules,"TECH1")) return 0;
    if (unit.HasCategory(rules,"TECH2")) return 1;
    if (unit.HasCategory(rules,"TECH3")) return 2;
    return -1;
}
} // namespace

void UserArmy::AddQuickSelect(UserUnit* unit) {
    if (!unit) return;
    const int priority=unit->QuickSelectPriority();
    std::size_t index=0;
    for (const auto& entry:mQuickSelect) {
        if (auto* other=entry.Get(); other && priority<other->QuickSelectPriority()) break;
        ++index;
    }
    // This is the UserEntity chain (+8), separate from IUnit and CScriptObject.
    ScopedWeakPtr<UserUnit> entry;
    entry.WeakLink::Set(&static_cast<UserEntity*>(unit)->mWeakHead);
    InsertWeak(mQuickSelect,index,1,entry);                                     // 0xaa4380, 0xaa3ca0
}

void UserArmy::RemoveQuickSelect(UserUnit* unit) {
    for (auto it=mQuickSelect.begin();it!=mQuickSelect.end();++it) {
        if (it->Get()==unit) {
            mQuickSelect.erase(it);                                           // 0xaa5ed0
            return;
        }
    }
}

UserArmy::QuickSelectList UserArmy::GetQuickSelect() const {
    return mQuickSelect;                                                       // 0xaa3b80
}

void UserArmy::SetIdleEngineer(UserUnit& unit,bool idle) { MarkIdle(mIdleEngineers,unit,idle); }
void UserArmy::SetIdleFactory(UserUnit& unit,bool idle) { MarkIdle(mIdleFactories,unit,idle); }
void UserArmy::SetIdleExperimental(UserUnit& unit,bool idle) { MarkIdle(mIdleExperimentals,unit,idle); }
UserSelection UserArmy::GetIdleEngineers() { return Snapshot(mIdleEngineers); }
UserSelection UserArmy::GetIdleFactories() { return Snapshot(mIdleFactories); }
UserSelection UserArmy::GetIdleExperimentals() { return Snapshot(mIdleExperimentals); }

bool UserWorldInput::CycleIdleEngineer() { return CycleIdle(false); }
bool UserWorldInput::CycleIdleFactory() { return CycleIdle(true); }

bool UserWorldInput::CycleIdle(bool factory) {
    auto* player=mOrders.player;
    auto* army=player?player->Army(mOrders.view.army):nullptr;
    if (!army) return false;
    auto candidates=factory?army->GetIdleFactories():army->GetIdleEngineers();
    UserSelection tiers[3];
    for (auto& entry:candidates) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit) continue;
        int level=Tier(*unit,mOrders.rules);
        if (level>=0) tiers[level].insert(entry);
    }

    // Mixed selections start at the highest occupied tier. One idle unit
    // advances within that tier, then down to the next nonempty tier.
    int highest=2;
    while (highest>=0 && tiers[highest].empty()) --highest;
    if (highest<0) return false;
    auto next=tiers[highest].begin();
    auto& selected=mOrders.view.selected;
    if (selected.size()==1) {
        auto* current=dynamic_cast<UserUnit*>(selected.begin()->second.Get());
        int level=current?Tier(*current,mOrders.rules):-1;
        if (level>=0) {
            auto it=tiers[level].find(current);                                // 0xab4ca0
            if (it!=tiers[level].end()) {
                if (++it!=tiers[level].end()) next=it;
                else {
                    --level;
                    while (level>=0 && tiers[level].empty()) --level;
                    if (level>=0) next=tiers[level].begin();
                }
            }
        }
    }

    if (!pad.command) throw std::logic_error("world view command console missing");
    UserSelection choice;
    choice.insert(*next);
    mOrders.Select(choice,true);
    pad.command("UI_TrackUnit WorldCamera");
    return true;
}

UserSelection UserWorldView::ValidAttackingUnits() const {
    auto selected=mOrders.Selected();
    auto* target=mOrders.cursorTarget.Get();
    UserSelection result;
    for (auto& entry:selected) {
        auto* unit=static_cast<UserUnit*>(entry.second.Get());
        if (unit && CanAttack(*unit,target,true)) result.insert(entry);
    }
    return result;
}
} // namespace Moho
