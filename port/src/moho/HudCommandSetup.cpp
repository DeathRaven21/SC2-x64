#include "HudCommandSetup.h"
#include "HudCommandScene.h"
#include "HudCommandSlots.h"
#include "HudCommandNames.h"
#include "HudCommandControls.h"
#include "UnitBlueprint.h"
#include "UserUnit.h"
#include "AbilityBlueprint.h"
#include <algorithm>

namespace Moho::ui {
void HudCommandSetup::Select(HudCommandScene& layout,const Units& units,const Frame& frame,
                             const RRuleGameRules* rules,const std::string& cannonIcon,const Refresh& refresh) {
    auto* panel=layout.panel.scene;
    if (!panel) return;
    for (unsigned i=0;i<layout.buttons.size();++i) {
        layout.buttons[i].clear();
        auto name="orders_abil_0"+std::to_string(i+1);
        if (auto* button=panel->Find(name.c_str())) button->userData=0;
    }
    abilities.owners.fill(nullptr);
    layout.available.clear();
    layout.common=unsigned(RULEUCC_Invalid);
    if (units.empty()) return;
    layout.common=unsigned(units.front()->mUnitVariable.mAttributes.mCommandCaps);
    bool include=true;
    HudCommandControls::AttackIcon icon;
    for (auto* unit:units) {
        auto& data=unit->mUnitVariable;
        const unsigned caps=data.mAttributes.mCommandCaps;
        layout.common&=caps;
        for (auto& name:HudCommandNames(caps&~0x3fu)) {
            if (name=="INVALID") continue;
            auto i=HudAbilitySlots::Preferred(layout,name);
            if (i<0 || !layout.buttons[i].empty()) continue;
            layout.buttons[i]=name;
            auto key="orders_abil_0"+std::to_string(i+1);
            if (auto* button=panel->Find(key.c_str())) button->userData=1;
        }
        icon.Include(unit->HasCategory(rules,"UNITLAUNCHER"),unit->mUnitConstant.mUnknown00);
        if (unit->IsBeingBuilt()) continue;
        if (!include || !data.mAbilities.size()) {
            include=false;
            continue;
        }
        // Selection collects the resource ID, while the refresh compares
        // that list to the base blueprint ID on each selected unit.
        for (auto& record:data.mAbilities) {
            if (!record.mBlueprint) continue;
            const auto& id=record.mBlueprint->mResourceId;
            auto equal=[&](const RResId& other) { return other.mName==id.mName.c_str(); };
            if (std::none_of(layout.available.begin(),layout.available.end(),equal))
                layout.available.push_back(id);
        }
    }
    auto* attack=panel->Find("orders_attack");
    if (icon.Update(attack,layout.cannon,cannonIcon) && refresh) refresh(*attack);
    HudCommandControls{*panel}.SetCommon(layout.common,refresh);
    Update(layout,units,frame,rules,false,include,refresh);
}

void HudCommandSetup::Tick(HudCommandScene& layout,const Units& units,const Frame& frame,
                           const RRuleGameRules* rules,const Refresh& refresh) {
    if (layout.panel.scene && !units.empty())
        Update(layout,units,frame,rules,true,!layout.available.empty(),refresh);
}

void HudCommandSetup::Update(HudCommandScene& layout,const Units& units,const Frame& frame,
                             const RRuleGameRules* rules,bool keepIcons,bool includeAbilities,
                             const Refresh& refresh) {
    std::vector<HudCommandSlots::Member> members;
    members.reserve(units.size());
    for (auto* unit:units) {
        auto& data=unit->mUnitVariable;
        members.push_back({data,dynamic_cast<const RUnitBlueprint*>(unit->mBlueprint),
            (data.mAttributes.mCommandCaps&RULEUCC_Transport) && unit->HasCategory(rules,"TELEPORTATION")});
    }
    HudCommandSlots::Update(*layout.panel.scene,layout.buttons,members,frame.tick,frame.fraction,
                            frame.stored,layout.stock,keepIcons,refresh);
    if (includeAbilities) abilities.Update(layout,units,frame,keepIcons,refresh);
}
} // namespace Moho::ui
