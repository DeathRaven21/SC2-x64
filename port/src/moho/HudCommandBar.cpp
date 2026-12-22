#include "HudCommandBar.h"
#include "AbilityBlueprint.h"
#include "ArmyVariableData.h"
#include "HudAbilityOrder.h"
#include "HudCommandNames.h"
#include "Localization.h"
#include "LuaTable.h"
#include "UISceneDraw.h"
#include "UserCommandMode.h"
#include "UserWorldView.h"
#include "gpg/Str.h"
#include <algorithm>
#include <vector>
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
std::string Title(lua_State* L,const std::string& text) {
    if (text.empty()) return {};
    auto value=LOC(L,text.c_str());
    if (value.compare(0,5,"<LOC ")==0) {
        auto end=value.find('>');
        if (end!=std::string::npos) value.erase(0,end+1);
    }
    return value;
}

using Units=std::vector<const UserUnit*>;
const UnitAbilityInfo* Ability(const UserUnit& unit,const std::string& id) {
    for (auto& item:unit.mUnitVariable.mAbilities)
        if (item.mBlueprint && item.mBlueprint->mBlueprintId==id) return &item;
    return nullptr;
}
bool Affordable(const RAbilityBlueprint& bp,const SSTIArmyVariableData* army,unsigned units) {
    auto& cost=bp.mResource.mOnActivate;
    if (!army || cost.mSourceAmount<=0) return true;
    auto& stored=army->mEconomy.mValues[0];
    float needed=cost.mSourceAmount*float(units);
    auto kind=gpg::STR_ToLower(cost.mSourceType.c_str());
    return kind=="mass" ? needed<=stored.mMass : kind!="energy" || needed<=stored.mEnergy;
}
bool CanUse(const UserUnit& unit,const UnitAbilityInfo& info,int tick) {
    if (!info.mEnabled || !info.CanActivate(tick) || unit.mUnitVariable.mUnknown04[2]) return false;
    for (auto& condition:info.mBlueprint->mActivationConditions) {
        if (condition.mConditionType==EAACT_CheckUnitState &&
            (std::uint64_t(unit.mUnitVariable.mUnknown20)&condition.mUnitStateMask)) return false;
        if (condition.mConditionType==EAACT_BuildProgress &&
            !(unit.mUnitVariable.mUnknown2C[3]>info.mBlueprint->mActivateOnBuildProgress)) return false;
    }
    return true;
}
} // namespace

const HudCommandBar::Entry* HudCommandBar::Find(const std::string& key) const {
    auto it=definitions.find(key);
    return it==definitions.end()?nullptr:&it->second;
}

bool HudCommandBar::Load(lua_State* L,Scene& panel) {
    slots={};
    definitions.clear();
    for (unsigned i=0;i<slots.size();++i) {
        auto name="orders_abil_0"+std::to_string(i+1);
        auto& slot=slots[i];
        slot.button=panel.Find(name.c_str());
        slot.clock=panel.Find(("sb_"+name).c_str());
        if (!slot.button || !slot.clock) return false;
    }
    if (!panel.Find("grp_command_ttip") || !panel.Find("label_order_tooltip")) return false;
    Stack stack{L};
    lua_newtable(L);
    lua_getglobal(L,"doscript");
    lua_pushliteral(L,"/lua/ui/game/Commands/orderstable.lua");
    lua_pushvalue(L,-3);
    if (lua_pcall(L,2,0,0)) return false;
    lua_getfield(L,-1,"UIOrdersTable");
    if (!lua_istable(L,-1)) return false;
    lua_pushnil(L);
    while (lua_next(L,-2)) {
        if (lua_type(L,-2)==LUA_TSTRING && lua_istable(L,-1)) {
            auto name=std::string(lua_tostring(L,-2));
            auto& cmd=definitions[name];
            cmd.name=name;
            cmd.title=Title(L,String(L,-1,"name"));
            cmd.bitmap=String(L,-1,"bitmapId");
            cmd.momentary=String(L,-1,"behavior")=="MomentaryOrderBehavior";
            lua_getfield(L,-1,"preferredSlot");
            cmd.slot=int(lua_tointeger(L,-1))-7;                               // 0xbc753c
            lua_pop(L,1);
        }
        lua_pop(L,1);
    }
    return !definitions.empty();
}

bool HudCommandBar::Update(ScenePainter& painter,const UserOrderContext& orders,int tick,float fraction) {
    for (auto& slot:slots) {
        slot.entry=nullptr;
        slot.ability=nullptr;
        slot.button->enabled=slot.button->visible=false;
        slot.clock->visible=false;
        slot.clock->style.fill=0;
    }
    unsigned focus=orders.view.army;
    const auto* army=focus<orders.armies.size()?orders.armies[focus]:nullptr;
    Units units;
    for (auto& item:orders.view.selected) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit || unit->mDead || ((unit->mId.value>>20)&255)!=focus) continue;
        units.push_back(unit);
    }
    if (units.empty()) return true;

    // Ordinary command caps take their preferred free slot before abilities.
    // A unit lacking the selected cap disables the button on mixed selections.
    unsigned common=~0u;
    for (auto* unit:units) {
        unsigned caps=unit->mUnitVariable.mAttributes.mCommandCaps;
        common&=caps;
        for (auto& name:HudCommandNames(caps&~0x3fu)) {
            auto* def=Find(name);
            if (!def || unsigned(def->slot)>=slots.size() || name=="RULEUCC_Ability") continue;
            auto& slot=slots[def->slot];
            if (!slot.entry) slot.entry=def;
        }
    }
    for (auto& slot:slots) if (slot.entry)
        slot.button->enabled=(common&unsigned(HudCommandCap(slot.entry->name)))!=0;

    // An ability needs a matching record on every selected unit. Track the
    // most recent cooldown across that group. Both the timer and the normal
    // command state use the published user frame, including after a load.
    for (auto& first:units.front()->mUnitVariable.mAbilities) {
        auto* bp=first.mBlueprint;
        if (!bp) continue;
        auto* def=Find(bp->mBlueprintId);
        if (!def || unsigned(def->slot)>=slots.size()) continue;
        int cooldown=-1;
        bool present=true,enabled=true,shown=false;
        for (auto* unit:units) {
            auto* ability=Ability(*unit,bp->mBlueprintId);
            if (!ability) { present=false;break; }
            shown|=ability->mEnabled;
            enabled&=CanUse(*unit,*ability,tick);
            if (ability->mState==EAST_InCooldown) {
                cooldown=std::max(cooldown,ability->mCooldownTick);
                enabled=false;
            }
        }
        if (!present || (!shown && !bp->mShowCmdButtonWhenDisabled)) continue;
        unsigned i=slots[def->slot].entry && !slots[def->slot].ability ? 0u:unsigned(def->slot);
        while (i<slots.size() && slots[i].entry) ++i;
        if (i==slots.size()) continue;
        auto& slot=slots[i];
        slot.ability=bp;
        slot.entry=def;
        if (army && army->mUnknown16C>0 && !bp->mCanUseDuringNoRush) enabled=false;
        if (army && army->mUnknown10E && def->name=="escapepod") enabled=false;
        slot.button->enabled=enabled && Affordable(*bp,army,unsigned(units.size()));
        // The original displays a whole-second start time and duration.
        if (cooldown>=0 && bp->mCooldown>=1.f) {
            float passed=(float(tick)+fraction)*.1f-float(cooldown/10);
            auto& bar=slot.clock->style;
            bar.fill=std::clamp(1.f-passed/float(int(bp->mCooldown)),0.f,1.f);
            bar.color=0xffff0000u;
            slot.clock->visible=bar.fill>0;
        }
    }
    for (auto& slot:slots) if (slot.entry) {
        auto& button=*slot.button;
        button.visible=true;
        auto bitmap=slot.ability?slot.ability->mOrderBitmapId:slot.entry->bitmap;
        if (bitmap.empty()) bitmap="genericaction";
        if (bitmap==slot.bitmap) continue;
        constexpr const char* suffix[]={"_u.dds","_o.dds","_w.dds","_d.dds"};
        for (unsigned j=0;j<4;++j)
            button.style.textures[j]="/textures/ui/common/icons/orders/pc_"+bitmap+suffix[j];
        if (!painter.Prepare(button)) return false;
        slot.bitmap=bitmap;
    }
    return true;
}

bool HudCommandBar::Visible() const {
    for (auto& slot:slots) if (slot.entry) return true;
    return false;
}

void HudCommandBar::Hover(Scene& scene,const Element* hover) const {
    auto* group=scene.Find("grp_command_ttip");
    group->SetVisible(false);
    if (!hover || !scene.visible) return;
    for (auto& slot:slots) if (slot.button==hover && slot.entry && !slot.entry->title.empty()) {
        scene.Find("label_order_tooltip")->style.text=slot.entry->title;
        group->SetVisible(true);
        return;
    }
}

void HudCommandBar::Activate(UserOrderContext& orders,const Element& button) const {
    if (!button.enabled || !button.visible) return;
    for (auto& slot:slots) if (slot.button==&button && slot.entry) {
        if (slot.ability) return ActivateAbility(orders,*slot.ability);
        auto& def=*slot.entry;
        if (def.momentary) {
            auto selected=orders.Selected();
            auto command=CommandForAction(HudCommandCap(def.name));
            if (command!=UNITCOMMAND_None) orders.Issue(selected,SUnitCommand(command),true,false);
        } else if (auto* L=orders.view.lua) {
            lua_newtable(L);
            lua_pushstring(L,def.name.c_str());
            lua_setfield(L,-2,"name");
            LuaObject data(L,-1);
            lua_pop(L,1);
            StartUserCommandMode(L,{"order",data});
        }
        return;
    }
}
} // namespace Moho::ui
