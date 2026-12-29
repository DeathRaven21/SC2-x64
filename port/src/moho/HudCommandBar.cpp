#include "HudCommandBar.h"
#include "AbilityBlueprint.h"
#include "ArmyVariableData.h"
#include "HudAbilityOrder.h"
#include "HudCommandControls.h"
#include "HudCommandScene.h"
#include "MauiEvent.h"
#include "UnitBlueprint.h"
#include "WorldViewFocus.h"
#include "LuaTable.h"
#include "UISceneDraw.h"
#include "UserOrder.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
std::string String(lua_State* L,int item,const char* key) {
    lua_getfield(L,item,key);
    auto* s=lua_tostring(L,-1);
    std::string value=s?s:"";
    lua_pop(L,1);
    return value;
}
const Action* HoverAction(const Element& owner,EMauiEventType type,const char* name) {
    auto it=owner.events.find(type);
    if (it!=owner.events.end())
        for (auto& action:it->second) if (action.name==name) return &action;
    return nullptr;
}
} // namespace

const HudCommandBar::Entry* HudCommandBar::Find(const std::string& key) const {
    auto it=definitions.find(key);
    return it==definitions.end()?nullptr:&it->second;
}

bool HudCommandBar::Load(HudCommandScene& scene) {
    layout=&scene;
    if (!scene.panel.scene || !LuaIsTable(scene.orders) || !LuaIsTable(scene.keys)) return false;
    auto& panel=*scene.panel.scene;
    auto* L=scene.orders.State();
    slots={};
    definitions.clear();
    tips={};
    selection={};
    prior={};
    previous=nullptr;
    attack=panel.Find("orders_attack");
    scene.cannon=false;
    setup={};
    current.clear();
    assigned.clear();
    for (unsigned i=0;i<slots.size();++i) {
        auto name="orders_abil_0"+std::to_string(i+1);
        auto& slot=slots[i];
        slot.button=panel.Find(name.c_str());
        slot.clock=panel.Find(("sb_"+name).c_str());
        if (!slot.button || !slot.clock || !panel.Find((name+"_num").c_str())) return false;
    }
    if (!panel.Find("grp_command_ttip") || !panel.Find("label_order_tooltip")) return false;
    Stack stack{L};
    tips.orders=scene.orders;
    tips.keys=scene.keys;
    if (!tips.orders.Push()) return false;
    lua_pushnil(L);
    while (lua_next(L,-2)) {
        if (lua_type(L,-2)==LUA_TSTRING && lua_istable(L,-1)) {
            auto name=std::string(lua_tostring(L,-2));
            auto& cmd=definitions[name];
            cmd.name=name;
            cmd.bitmap=String(L,-1,"bitmapId");
            cmd.behavior=String(L,-1,"behavior");
        }
        lua_pop(L,1);
    }
    return !definitions.empty();
}

bool HudCommandBar::Update(Scene& panel,ScenePainter& painter,const UserOrderContext& orders,int tick,float fraction) {
    if (!layout || layout->panel.scene!=&panel) return false;
    unsigned focus=orders.view.army;
    const auto* army=focus<orders.armies.size()?orders.armies[focus]:nullptr;
    HudAbilitySlots::Units units;
    current.clear();
    for (auto& item:orders.view.selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit || unit->mDead || ((unit->mId.value>>20)&255)!=focus) continue;
        units.push_back(unit);
        auto& data=unit->mUnitVariable;
        current.emplace_back(unit->mId.value,unsigned(data.mAttributes.mCommandCaps),
                             unit->IsBeingBuilt(),nullptr);
        for (auto& record:data.mAbilities)
            current.emplace_back(unit->mId.value,0,record.mEnabled,record.mBlueprint);
    }
    selection={};
    if (army) {
        stored=army->mEconomy.mValues[0];
        selection.balance=&stored;
    }
    HudAbilitySlots::Frame frame{tick,fraction,selection.balance,
        army && army->mUnknown16C>0,army && army->mUnknown10E};
    // Reassign slots on a selection, capability or ability list change.
    // Tick keeps the icons and refreshes funds, availability and clocks.
    if (current!=assigned) {
        auto* fire=Find("unitcannon_fire");
        bool was=layout->cannon;
        setup.Select(*layout,units,frame,orders.rules,fire?fire->bitmap:"attack");
        if (was!=layout->cannon && attack && !painter.Prepare(*attack)) return false;
        assigned.swap(current);
    } else setup.Tick(*layout,units,frame,orders.rules);

    hudCommands.common=layout->common;
    hudCommands.buttons=layout->buttons;
    if (!units.empty()) selection.first=dynamic_cast<const RUnitBlueprint*>(units.front()->mBlueprint);
    selection.count=unsigned(units.size());
    selection.cannon=layout->cannon;
    tips.color=[&painter](const char* key) { return painter.Color(key,0xffffffffu); };
    tips.stock.offensive=layout->stock.offensive;
    tips.stock.defensive=layout->stock.defensive;
    for (unsigned i=0;i<slots.size();++i) {
        auto& slot=slots[i];
        auto& button=*slot.button;
        slot.ability=setup.abilities.owners[i];
        slot.entry=Find(slot.ability?slot.ability->mBlueprintId:layout->buttons[i]);
        slot.activated=false;
        if (slot.ability && !units.empty())
            if (auto* info=units.front()->FindAbility(slot.ability->mBlueprintId))
                slot.activated=info->mState==EAST_Activated;
        // Unassigned commands keep their disabled pc_empty.dds button.
        // A selection with no extra orders still shows the whole grid.
        button.visible=!units.empty();
        if (!slot.entry || !button.visible) {
            button.enabled=false;
            slot.clock->SetVisible(false);
        }
        if (!button.visible) continue;
        auto& path=button.style.textures[0];
        if (path!=slot.preparedPath) {
            if (!painter.Prepare(button)) return false;
            slot.preparedPath=path;
        }
    }
    return true;
}

const Element* HudCommandBar::ClockAt(const Element& button,int x,int y) const {
    for (const auto& slot:slots) {
        if (slot.button!=&button || !slot.entry || !slot.clock) continue;
        if (slot.clock->visible && !slot.clock->skipHit && slot.clock->Hit(x,y)) return slot.clock;
        break;
    }
    return nullptr;
}

bool HudCommandBar::Visible() const {
    for (auto& slot:slots) if (slot.entry) return true;
    return false;
}

void HudCommandBar::Hover(Scene& scene,const Element* hover,
                          const std::function<std::string(const char*,const char*)>& text) {
    auto* sender=scene.visible && hover && hover->visible?scene.Find(hover->name.c_str()):nullptr;
    if (sender!=hover) sender=nullptr;
    if (previous && previous!=sender) {
        if (HoverAction(*previous,MET_MouseExit,"HideRetaliateToolTip"))
            HudCommandControls{scene}.HideTooltip();
        else
            HudCommandControls::HideAbilityTooltip(previous,scene.Find("grp_command_ttip"),
                                                  scene.Find("grp_cmd_res_ttip"));
        previous=nullptr;
    }
    if (!sender) return;
    // The three fire choices share the order label with their parent button
    // but read a commands_menu key from their own mouse-enter action.
    if (auto* tip=HoverAction(*sender,MET_MouseEnter,"ShowRetaliateToolTip")) {
        if (previous!=sender) HudCommandControls{scene}.ShowTooltip(tip->argument,text);
        previous=sender;
        return;
    }
    auto* action=HoverAction(*sender,MET_MouseEnter,"CommandEnter");
    if (!action) return;
    auto next=selection;
    if (action->argument=="xtra") {
        for (auto& slot:slots) if (slot.button==hover && slot.entry) {
            next.command=slot.entry->name;
            next.ability=slot.ability;
            next.activated=slot.activated;
            break;
        }
    }

    // A slot can be reassigned or change toggle state without mouse motion.
    if (previous==hover && prior.command==next.command && prior.ability==next.ability &&
        prior.activated==next.activated && prior.cannon==next.cannon && prior.first==next.first &&
        prior.count==next.count) {
        tips.stock.Update(&scene,false,next.balance,tips.color);
        return;
    }
    tips.CommandEnter(&scene,true,hover,action->argument,next);
    previous=sender;
    prior=next;
}

void HudCommandBar::Activate(UserOrderContext& orders,const Element& button) const {
    if (!button.enabled || !button.visible) return;
    for (auto& slot:slots) if (slot.button==&button && slot.entry) {
        auto& def=*slot.entry;
        CommandXtra(orders,1,slot.ability,def.name,def.behavior);
        return;
    }
}
} // namespace Moho::ui
