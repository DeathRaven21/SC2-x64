#include "HudControllerSlots.h"
#include "HudCommandNames.h"
#include "AbilityBlueprint.h"
#include "ArmyVariableData.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "UISceneButton.h"
#include "UnitBlueprint.h"
#include <cstdio>
#include <optional>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
std::optional<std::string> ReadString(const LuaObject& table,const char* name) {
    auto entry=LuaRawField(table,name);
    if (!entry.Push()) return {};
    std::optional<std::string> value;
    if (auto* text=lua_tostring(entry.State(),-1)) value=text;
    lua_pop(entry.State(),1);
    return value;
}
bool Excluded(const LuaObject& table) {
    auto enabled=LuaRawField(table,"exclude_gamepad_menu");
    if (!enabled.Push()) return false;
    bool value=lua_toboolean(enabled.State(),-1)!=0;
    lua_pop(enabled.State(),1);
    return value;
}
std::optional<int> Position(const LuaObject& table) {
    auto pos=LuaRawField(table,"slot_pos");
    if (!pos.Push()) return {};
    auto* L=pos.State();
    std::optional<int> value;
    if (!lua_isnil(L,-1)) {
        double n=lua_tonumber(L,-1);
        value=n>-1 && n<4?int(n):-1;
    }
    lua_pop(L,1);
    return value;
}
void CostLabel(Element* label,float amount) {
    if (!label) return;
    char text[64]{};
    std::snprintf(text,sizeof text,"%0.0f",double(amount));
    label->style.text=text;
    label->style.localize=false;
}
} // namespace

void HudControllerSlots::Update(const Units& units,const Frame& frame,bool keepIcons) {
    if (units.empty()) return;
    auto* first=units.front();
    auto& data=first->mUnitVariable;
    auto has=[&](const UserUnit& unit,const char* name) {
        return frame.category?frame.category(unit,name):unit.HasCategory(frame.rules,name);
    };
    auto visible=[](Element* item,bool value) { if (item) item->SetVisible(value); };
    auto label=[](Element* item,const std::string& value) {
        if (!item) return;
        item->style.text=value;
        item->style.localize=false;
    };
    for (auto& row:layout.counts) visible(row.background,false);
    if (units.size()==1 && has(*first,"STRATEGIC") && has(*first,"SILO")) {
        auto show=[&](unsigned index,unsigned ammo) {
            auto& row=layout.counts[index];
            visible(row.background,true);
            int queued=data.mUnknown3C[0][ammo];
            visible(row.queued,queued!=0);
            if (queued) label(row.queued,std::to_string(queued));
            label(row.value,std::to_string(data.mUnknown3C[1][ammo])+"/"+
                            std::to_string(data.mUnknown3C[2][ammo]));
        };
        if (has(*first,"NUKE")) show(0,2);
        if (has(*first,"ANTIMISSILE")) show(1,1);
    }
    for (auto& row:layout.costs) visible(row.group,false);
    auto& ids=layout.controllerAbilities;
    auto& progress=layout.controllerGroups[0];
    auto& states=layout.controllerGroups[1];
    if (!keepIcons) {
        progress.clear();
        states.clear();
        ids.clear();
    }
    for (auto& slot:layout.directions) {
        visible(slot.icon,false);
        slot.command=unsigned(RULEUCC_Invalid);
    }

    unsigned caps=data.mAttributes.mCommandCaps;
    if (units.size()==1) {
        const float now=(float(frame.tick)+frame.fraction)*.1f;
        // The original ORs each individual movement flag into the mask.
        // Once any non-basic command exists, both timers are refreshed.
        if (caps&~0x3fu) {
            auto* bp=dynamic_cast<const RUnitBlueprint*>(first->mBlueprint);
            auto timer=[&](const char* key,int stamp,float seconds,bool jump) {
                progress[key]=0;
                states[key]=0;
                const int start=stamp/10,duration=int(seconds);
                bool pending=jump?float(int(now))<float(start)+float(duration):
                                  int(now)<int(unsigned(start)+unsigned(duration));
                if (now!=0 && pending) {
                    progress[key]=(now-float(start))/float(duration);
                    states[key]=2;
                }
            };
            if (bp) {
                timer("RULEUCC_Teleport",data.mUnknown04[4],bp->mGeneral.mTeleportCooldown,false);
                timer("RULEUCC_Jump",data.mUnknown04[3],bp->mGeneral.mJumpCooldown,true);
            }
        }
        for (const auto& record:data.mAbilities) {
            if (!record.mBlueprint) continue;
            auto& name=record.mBlueprint->mResourceId.mName;
            progress[name]=0;
            states[name]=float(record.mState);
            if (int(record.mState)!=2) continue;
            int duration=int(record.mBlueprint->mCooldown);
            if (!duration) continue;
            float fraction=(now-float(record.mCooldownTick/10))/float(duration);
            if (fraction<=1) progress[name]=fraction;
        }
    }
    bool artillery=true,include=true;
    for (auto* unit:units) {
        const auto& member=unit->mUnitVariable;
        caps&=unsigned(member.mAttributes.mCommandCaps);
        if (!has(*unit,"ARTILLERY")) artillery=false;
        if (keepIcons) continue;
        if (!include || member.mAbilities.empty()) {
            include=false;
            ids.clear();
            continue;
        }
        for (const auto& record:member.mAbilities) {
            if (!record.mEnabled || !record.mBlueprint) continue;
            const auto& id=record.mBlueprint->mResourceId;
            auto& name=id.mName;
            auto [it,added]=states.emplace(name,float(record.mState));
            if (!added && int(record.mState)==2) it->second=2;
            // The first unit supplies the list in blueprint order. Later
            // units update states but do not add their own unique entries.
            if (unit==first) ids.push_back(id);
            else if (ids.empty()) include=false;
        }
    }
    if (caps&RULEUCC_Pause) caps^=artillery?RULEUCC_Stop:RULEUCC_Pause;
    costCount=0;
    auto names=HudCommandNames(caps);
    for (bool fixed:{true,false})
        for (const auto& name:names) Assign(units,frame,name,false,fixed);
    for (bool fixed:{true,false})
        for (const auto& id:ids) Assign(units,frame,id.mName,true,fixed);
}

void HudControllerSlots::Assign(const Units& units,const Frame& frame,const std::string& name,
                                bool ability,bool fixed) {
    if (!LuaIsTable(layout.orders)) return;
    auto entry=LuaRawField(layout.orders,name.c_str());
    if (!LuaIsTable(entry) || Excluded(entry)) return;
    auto pos=Position(entry);
    if (fixed!=pos.has_value()) return;
    auto bitmap=ReadString(entry,"bitmapId");
    if (!bitmap) return;
    const RAbilityBlueprint* bp=nullptr;
    bool immediate=false;
    if (ability) {
        if (!frame.rules) return;
        bp=frame.rules->FindAbility(RResId(name.c_str()));
        if (!bp) return;
        immediate=bp->mCommandType==EACT_Immediate || bp->mCommandType==EACT_Toggle;
    } else {
        auto behavior=ReadString(entry,"behavior");
        immediate=behavior && *behavior!="StandardOrderBehavior";
    }
    auto cap=RULEUCC_Invalid;
    if (auto* type=gpg::RTYPE_Of<ERuleBPUnitCommandCaps>())
        type->SetLexical({&cap,type},name.c_str());
    bool right=immediate && name!="escapepod";
    HudCommandScene::Direction* target=nullptr;
    for (int j=0;j<4;++j) {
        if (fixed && *pos!=j) continue;
        auto& item=layout.directions[(right?4:0)+j];
        if (item.command==unsigned(RULEUCC_Invalid) ||
            (right && fixed && item.command==unsigned(cap))) {
            target=&item;
            break;
        }
    }
    if (!target) return;
    auto& slot=*target;
    slot.command=ability?unsigned(RULEUCC_Ability):unsigned(cap);
    if (ability) slot.ability=name;
    auto* icon=slot.icon;
    auto* clock=slot.status;
    if (icon) icon->SetVisible(true);
    if (slot.flash) slot.flash->SetVisible(false);

    const auto image="/textures/ui/common/icons/orders/360_hd_"+*bitmap;
    const auto normal=image+"_u.dds";
    const auto disabled=image+"_d.dds";
    if (costCount<3) {
        float mass=0,energy=0;
        auto* first=units.empty()?nullptr:dynamic_cast<RUnitBlueprint*>(units.front()->mBlueprint);
        if (HudCommandCost::Quote(name,bp,first,unsigned(units.size()),mass,energy)) {
            auto& cost=layout.costs[costCount++];
            if (cost.group) cost.group->SetVisible(true);
            if (cost.icon && texture) texture(*cost.icon,normal.c_str());
            CostLabel(cost.mass,mass);
            CostLabel(cost.energy,energy);
        }
    }
    auto& progress=layout.controllerGroups[0];
    auto& states=layout.controllerGroups[1];
    auto it=progress.find(name);
    if (clock) {
        bool cooling=it!=progress.end() && it->second>0 && it->second<1;
        clock->SetVisible(cooling);
        if (cooling) {
            clock->style.fill=1.f-it->second;
            clock->style.color=0xffff0000u;
        }
    }
    if (!icon) return;
    SetButtonTextures(*icon,normal.c_str(),normal.c_str(),normal.c_str(),disabled.c_str(),prepare,refresh);
    auto enable=[&](bool value) {
        icon->enabled=value;
        if (refresh) refresh(*icon);
    };
    auto* unit=units.size()==1?units.front():nullptr;
    auto state=states.find(name);
    auto* first=units.empty()?nullptr:units.front();
    bool building=first && first->HasState(UNITSTATE_Building);
    float built=first?first->mUnitVariable.mUnknown2C[3]:0.f;
    bool threshold=bp && bp->HasCondition(EAACT_BuildProgress);
    bool blocked=state!=states.end() &&
        (state->second==2.f || (state->second==1.f && bp && bp->mCommandType!=EACT_Toggle) ||
         (unit && threshold && (!building || built<bp->mActivateOnBuildProgress)));
    enable(!blocked);
    if (!blocked) {
        SetButtonState(*icon,0,refresh);
        auto index=(immediate?4u:0u)+slot.index;
        if (index<frame.held.size() && frame.held[index]) {
            SetButtonState(*icon,2,refresh);
            if (slot.flash) slot.flash->SetVisible(true);
        }
    } else if (clock && threshold) {
        float fraction=building && bp->mActivateOnBuildProgress>0?
            built/bp->mActivateOnBuildProgress:-1.f;
        bool valid=fraction>=0 && fraction<=1;
        clock->SetVisible(valid);
        if (valid) {
            clock->style.fill=fraction;
            clock->style.color=0xffffff00u;
        }
    }
    if (bp && unit) {
        if (unit->mUnitVariable.mUnknown04[2]) enable(false);
        bool noRush=frame.army && frame.army->mUnknown16C>0 && !bp->mCanUseDuringNoRush;
        bool escaped=frame.army && name=="escapepod" && frame.army->mUnknown10E;
        auto* record=unit->FindAbility(bp->mBlueprintId);
        if (record && (!record->CanActivate(frame.tick) || noRush || escaped)) enable(false);
    }
}
} // namespace Moho::ui
