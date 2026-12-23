#include "HudCommandAction.h"
#include "AbilityBlueprint.h"
#include "ArmyVariableData.h"
#include "UIScene.h"
#include "UISceneAnimation.h"
#include "UISceneNavigation.h"
#include "UserWorldInput.h"
#include "UnitBlueprint.h"
#include "GameRules.h"
#include "HudAbilityOrder.h"
#include "HudCommandNames.h"
#include "HudCommandScene.h"
#include "Localization.h"
#include "LuaTable.h"
#include "UIDialog.h"
#include "UserOrder.h"
#include <optional>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
std::optional<std::string> Field(const LuaObject& definition,const char* key) {
    if (!LuaIsTable(definition)) return {};
    auto value=LuaRawField(definition,key);
    if (!value.Push()) return {};
    std::optional<std::string> text;
    if (auto* str=lua_tostring(value.State(),-1)) text=str;
    lua_pop(value.State(),1);
    return text;
}
} // namespace

RAbilityBlueprint* HudCommandAction::Lookup(const std::string& ability) const {
    return orders.rules ? orders.rules->FindAbility(RResId(ability.c_str())) : nullptr;
}

LuaObject HudCommandAction::Definition(unsigned command,const std::string& ability) const {
    if (!LuaIsTable(layout.orders)) return {};
    if (command==RULEUCC_Ability) {
        auto* bp=Lookup(ability);
        if (!bp) return {};
        return LuaRawField(layout.orders,bp->mBlueprintId.c_str());
    }
    auto names=HudCommandNames(command);
    return names.empty()?LuaObject{}:LuaRawField(layout.orders,names.front().c_str());
}

void HudCommandAction::Bind(WorldController& pad) {
    pad.shortcut=[weak=std::weak_ptr<Pending>(lifetime)](unsigned slot,const char* name,unsigned caps) {
        auto owner=weak.lock();
        return owner && owner->owner->Shortcut(slot,name,caps);
    };
}

bool HudCommandAction::Shortcut(unsigned slot,const char* name,unsigned caps) {
    auto* scene=layout.commands;
    if (!scene || slot>=4) return false;
    layout.panel.transitions.SetVisible(*scene,true);
    SetVisibleByName(scene->Layers(),"_flash",false);
    struct Entry { const char *icon,*flash;unsigned cap; };
    static constexpr Entry entries[]={
        {"l_up_icon","l_up_flash",RULEUCC_Patrol},
        {"l_lf_icon","l_lf_flash",RULEUCC_Reclaim},
        {"l_rt_icon","l_rt_flash",RULEUCC_Capture},
        {"l_dn_icon","l_dn_flash",RULEUCC_Attack}
    };
    auto enable=[&](Element& e,bool active) {
        e.enabled=active;
        if (refresh) refresh(e);
    };
    // Only the up icon is reset before the current direction is enabled.
    for (unsigned k:{0u,3u,1u,2u}) {
        if (auto* icon=scene->Find(entries[k].icon)) {
            if (!k) enable(*icon,false);
            icon->SetVisible((caps&entries[k].cap)!=0);
        }
        if (auto* flash=scene->Find(entries[k].flash)) flash->SetVisible(false);
    }
    auto* icon=scene->Find(entries[slot].icon);
    if (icon) enable(*icon,true);
    if (auto* flash=scene->Find(entries[slot].flash)) flash->SetVisible(true);
    auto* label=scene->Find("label_abil_name");
    if (label) label->SetVisible(true);
    bool ready=false;
    LuaObject def;
    if (name && LuaIsTable(layout.orders)) def=LuaRawField(layout.orders,name);
    if (icon && icon->visible && LuaIsTable(def)) {
        if (auto caption=Field(def,"name")) {
            if (label) {
                label->style.text=LOC(orders.view.lua,caption->c_str());
                label->style.localize=false;
                label->SetVisible(true);
            }
            ready=true;
        }
    } else if (label) label->SetVisible(false);
    if (shortcutAnimations)
        shortcutAnimations->Play("fade_out",false,[weak=std::weak_ptr<Pending>(lifetime)] {
            if (auto p=weak.lock()) {                                         // 0xbce2e0
                auto& panel=p->owner->layout;
                if (panel.commands) panel.panel.transitions.SetVisible(*panel.commands,false);
            }
        });
    return ready;
}

HudCommandInput HudCommandAction::Inputs() {
    auto weak=std::weak_ptr<Pending>(lifetime);
    return {layout,
        [weak](unsigned command,const std::string& id) {
            if (auto p=weak.lock()) p->owner->Preview(command,id);
        },
        [weak](unsigned command,const std::string& id) {
            if (auto p=weak.lock()) p->owner->Release(command,id);
        }};
}

void HudCommandAction::Preview(unsigned command,const std::string& ability) {
    if (command==unsigned(RULEUCC_Invalid)) return;
    auto selected=orders.Selected();
    unsigned pool=0;
    if (command==RULEUCC_SiloBuildAntiNuke || command==RULEUCC_SiloBuildRedirectNuke) pool=1;
    if (command==RULEUCC_SiloBuildNuke || command==RULEUCC_SiloBuildEMP) pool=2;
    if (pool && selected.size()==1) {
        auto* unit=dynamic_cast<UserUnit*>(selected.begin()->second.Get());
        if (unit) {
            const unsigned owner=(unit->mId.value>>20)&255;
            auto* army=owner<orders.armies.size()?orders.armies[owner]:nullptr;
            if (army) {
                auto& stock=unit->mUnitVariable.mUnknown3C;
                auto& funds=army->mEconomy.mValues[0];
                float mass=0,energy=0;
                auto* bp=dynamic_cast<const RUnitBlueprint*>(unit->mBlueprint);
                HudCommandCost::Quote(HudCommandNames(command).front(),nullptr,bp,1,mass,energy);
                // The capacity check includes queued ammunition. Sum as a
                // 32-bit word before comparing the signed counters.
                int count=int(unsigned(stock[0][pool])+unsigned(stock[1][pool]));
                if (count>=stock[2][pool] || energy>funds.mEnergy || mass>funds.mMass) {
                    if (sound) sound("SC2/SC2/Interface/XBOX360/Research/snd_UI_360_Research_Buy_Failure");
                    return;
                }
            }
        }
    }
    if (sound) sound("SC2/UI/Controller/snd_UI_controler_Dpad_Rollover");
    auto* scene=layout.panel.scene;
    auto* label=scene?scene->Find("label_abil_name"):nullptr;
    if (!label) return;
    label->SetVisible(true);
    auto definition=Definition(command,ability);
    if (auto name=Field(definition,"name")) {
        label->style.text=LOC(orders.view.lua,name->c_str());
        label->style.localize=false;
    }
}

void HudCommandAction::Release(unsigned command,const std::string& ability) {
    if (command==unsigned(RULEUCC_Invalid)) return;
    layout.hovered=command;
    layout.activeAbility=ability;
    auto definition=Definition(command,ability);
    if (!LuaIsTable(definition)) return;
    auto warning=Field(definition,"warningText");
    if (!warning) {
        Confirm();
        return;
    }
    if (!dialog) return;
    auto text=LOC(orders.view.lua,warning->c_str());
    auto cancel=localize?localize(nullptr,"dialog_cancel"):"dialog_cancel";
    auto ok=localize?localize(nullptr,"dialog_ok"):"dialog_ok";
    DialogRequest request;
    request.text=text.c_str();
    request.labels={ok.c_str(),cancel.c_str(),nullptr};
    request.pause=true;
    request.callbacks[0]=[weak=std::weak_ptr<Pending>(lifetime)] {    // 0xbce330
        if (auto p=weak.lock()) p->owner->Confirm();
    };
    dialog(request);
}

void HudCommandAction::Confirm() {
    // A deferred response consults the current command and current rules.
    auto command=layout.hovered;
    if (command==unsigned(RULEUCC_Invalid) || !LuaIsTable(layout.orders)) return;
    if (command==RULEUCC_Ability) {
        if (auto* bp=Lookup(layout.activeAbility)) {
            auto definition=LuaRawField(layout.orders,bp->mBlueprintId.c_str());
            ActivateAbility(orders,*bp);
        }
        return;
    }
    auto names=HudCommandNames(command);
    if (names.empty()) return;
    auto definition=LuaRawField(layout.orders,names.front().c_str());
    if (auto behavior=Field(definition,"behavior"))
        ActivateOrderMask(orders,command,*behavior);
}
} // namespace Moho::ui
