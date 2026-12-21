#include "UserWorldView.h"
#include "ArmyVariableData.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"

namespace Moho {
namespace {
struct SelectionCaps {
    unsigned bits=0;
    bool ignoreAlliances=true,allLaunchers=true,allNuke=true,includesTarget=false;
    SelectionCaps(const UserOrderContext& orders,const UserEntity* target,bool controller) {
        for (auto& entry:orders.view.selected) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
            if (!unit) continue;
            auto* bp=unit->mBlueprint?unit->mBlueprint->AsUnit():nullptr;
            unsigned caps=unit->mUnitVariable.mAttributes.mCommandCaps;
            bits|=caps;
            if (!bp || !bp->mAI.mAttacker.mIgnoreAlliances) ignoreAlliances=false;
            if (unit==target) includesTarget=true;
            if (controller) {
                if (!unit->HasCategory(orders.rules,"UNITLAUNCHER")) allLaunchers=false;
                if (!(caps&RULEUCC_Nuke)) allNuke=false;
            }
        }
    }
    bool Has(ERuleBPUnitCommandCaps cap) const { return (bits&unsigned(cap))!=0; }
};
} // namespace

WorldOrderEvent UserWorldView::ContextEvent(const WorldCursor& cursor,unsigned keys,
                                           const WorldOrderServices& services,bool controller) const {
    WorldOrderEvent event(cursor,keys);
    auto current=mOrders.view.army;
    if (current>=mOrders.armies.size() || !mOrders.armies[current]) return event;
    auto mode=GetUserCommandMode(mOrders.view.lua);
    if (!mode.name.empty()) {
        if (controller) ApplyMode(event,mode,true,false);
        else event.kind=WorldOrderEvent::Cancel;
        return event;
    }
    event.commandId=cursor.hoveredCommand;
    auto issue=[&](ERuleBPUnitCommandCaps action) {
        event.kind=WorldOrderEvent::Command;
        event.action=action;
        return event;
    };

    auto* target=cursor.target.Get();
    SelectionCaps selected(mOrders,target,controller);
    if (!target) {
        auto* command=mOrders.commands.Find(cursor.hoveredCommand);
        if (command && selected.Has(RULEUCC_Attack) &&
            (command->Type()==UNITCOMMAND_Attack || command->Type()==UNITCOMMAND_FormAttack))
            return issue(RULEUCC_Attack);
        if (selected.Has(RULEUCC_Move)) return issue(RULEUCC_Move);
        if (controller && selected.allLaunchers && selected.Has(RULEUCC_Attack))
            return issue(RULEUCC_Attack);
        if (controller && selected.Has(RULEUCC_Nuke)) return issue(RULEUCC_Nuke);
        return event;
    }

    auto has=[&](const char* category) { return target->HasCategory(mOrders.rules,category); };
    auto* unit=dynamic_cast<UserUnit*>(target);
    auto* bp=unit && unit->mBlueprint?unit->mBlueprint->AsUnit():nullptr;
    auto* attrs=unit?&unit->mUnitVariable.mAttributes:nullptr;
    bool attached=unit && unit->mUnitVariable.mFlags68[2];
    bool capturable=attrs && attrs->mUnknownB5 && !attached;
    bool repairable=attrs && attrs->mUnknownB6 && !attached;
    bool reclaimable=target->mBlueprint && !attached && (has("RECLAIMABLE") || target->mBeingBuilt);

    unsigned army=(target->mId.value>>20)&255u;
    bool known=target->mId.value!=0xf0000000u && army!=255 &&
               army<mOrders.armies.size() && mOrders.armies[army];
    bool same=known && MatchesArmy(*target);
    const auto& sets=mOrders.armies[current]->mSets;
    bool enemy=known && sets[ALLIANCE_Enemy].Contains(army);
    bool ally=known && sets[ALLIANCE_Ally].Contains(army);
    bool hostile=enemy || (bp && bp->mGeneral.mEnvironmental && !has("VENDOR")) ||
                 (ally && selected.ignoreAlliances);
    if (hostile && selected.Has(RULEUCC_Attack) && HasAttacker(target))
        return issue(controller && selected.allNuke?RULEUCC_Nuke:RULEUCC_Attack);
    if (!ally && !target->mBeingBuilt && capturable && selected.Has(RULEUCC_Capture))
        return issue(RULEUCC_Capture);
    if (selected.Has(RULEUCC_Reclaim) && reclaimable && (enemy || !known || has("RECLAIMFRIENDLY")))
        return issue(RULEUCC_Reclaim);

    if (same && selected.Has(RULEUCC_CallTransport) && CanBoard(target))
        return issue(RULEUCC_CallTransport);
    if (!controller && same && unit && selected.Has(RULEUCC_Dock) && CanBoard(target))
        return issue(RULEUCC_Dock);
    if (ally && unit && selected.Has(RULEUCC_CallTransport) && has("TRANSPORTALLIES") && CanBoard(target))
        return issue(RULEUCC_CallTransport);
    if (same && has("FERRYBEACON") && AllFactories()) return issue(RULEUCC_CallTransport);
    if (enemy && unit && selected.Has(RULEUCC_CallTransport) && !HasAttacker(target) &&
        has("TRANSPORTENEMIES") && CanBoard(target))
        return issue(RULEUCC_CallTransport);

    if (enemy) {
        if (selected.Has(RULEUCC_Attack) && !HasAttacker(target)) return issue(RULEUCC_Invalid);
    } else {
        if (unit && unit->HasState(UNITSTATE_Resurrectable) && selected.Has(RULEUCC_Resurrect))
            return issue(RULEUCC_Resurrect);
        if (selected.Has(RULEUCC_OpenVendor) && has("VENDOR")) return issue(RULEUCC_OpenVendor);
        auto* preferences=services.preferences?services.preferences:mOrders.view.lua;
        bool switched=GetUserOption(preferences,"switch_right_click_behavior");
        if (!selected.includesTarget) {
            bool repair=selected.Has(RULEUCC_Repair) && repairable;
            bool guard=selected.Has(RULEUCC_Guard);
            if (!switched) {
                if (repair && (!target->mBeingBuilt || !unit->HasState(UNITSTATE_HasEngineerBuilding))) {
                    auto move=unsigned(unit->mUnitVariable.mMovement);
                    if ((move>=1 && move<=9) || (!has("FACTORY") && !has("SILO")))
                        return issue(RULEUCC_Guard);
                }
                if (guard && !has("CAMPAIGNGATE") && unit && !OnlyTarget(unit) && services.spacing>0 &&
                    (!(attrs->mCommandCaps&RULEUCC_CallTransport) || !CanPickUp(target)))
                    return issue(RULEUCC_Guard);
            }
            if (repair && ((ally && target->mHealth<target->mMaxHealth) || unit->HasState(UNITSTATE_Upgrading)))
                return issue(RULEUCC_Guard);
            if (switched && guard) return issue(RULEUCC_Guard);
        }
    }
    if (selected.Has(RULEUCC_Move) && !has("FACTORY")) return issue(RULEUCC_Move);
    return event;
}
} // namespace Moho
