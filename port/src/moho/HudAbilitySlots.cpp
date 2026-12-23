#include "HudAbilitySlots.h"
#include "HudAbilityList.h"
#include "HudCommandScene.h"
#include "HudCommandCost.h"
#include "AbilityBlueprint.h"
#include "UnitEnums.h"
#include "UserUnit.h"
#include "UISceneButton.h"
#include "LuaTable.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
using Units=HudAbilitySlots::Units;
using Frame=HudAbilitySlots::Frame;
void Gather(HudCommandScene& layout,const Units& units) {
    command::Erase(layout.abilities,0,layout.abilities.size());
    layout.names.clear();
    if (units.empty()) return;
    for (auto& id:layout.available) {
        bool ready=true;
        const UnitAbilityInfo* last=nullptr;
        for (auto* unit:units) {
            last=unit->FindAbility(id.mName);
            if (!last) break;
            if (last->mState!=EAST_Ready && last->mState!=EAST_Interrupted) ready=false;
        }
        if (!last) continue;
        if (ready) layout.names.push_back(id.mName);
        // The final member supplies the displayed record, even for a
        // mixed selection. The ready-name test above requires every member.
        command::Append(layout.abilities,*last);
    }
}

void Textures(Element& button,const RAbilityBlueprint* ability,
              const std::function<void(Element&)>& refresh) {
    const std::string root="/textures/ui/common/icons/orders/pc_";
    if (!ability) {
        auto path=root+"empty.dds";
        auto* name=path.c_str();
        SetButtonTextures(button,name,name,name,name,{},refresh);
    } else {
        auto path=root+(ability->mOrderBitmapId.empty()?"genericaction":ability->mOrderBitmapId);
        SetButtonTextures(button,(path+"_u.dds").c_str(),(path+"_w.dds").c_str(),
                          (path+"_o.dds").c_str(),(path+"_d.dds").c_str(),{},refresh);
    }
}

bool Building(const UserUnit& unit,unsigned slot,Element& clock) {
    bool allowed=true;
    const float progress=unit.mUnitVariable.mUnknown2C[3];
    // The build threshold comes from the clicked slot index. The visible
    // fill is scaled separately by the current condition's blueprint.
    for (auto& current:unit.mUnitVariable.mAbilities) {
        auto* bp=current.mBlueprint;
        if (!bp || !bp->HasCondition(EAACT_BuildProgress)) continue;
        const bool building=unit.HasState(UNITSTATE_Building);
        auto* at=unit.GetAbility(int(slot));
        if (building && at && at->mBlueprint && !(at->mBlueprint->mActivateOnBuildProgress>progress)) continue;
        allowed=false;
        if (!building || !(bp->mActivateOnBuildProgress>0)) {
            clock.SetVisible(false);
            continue;
        }
        float fill=progress/bp->mActivateOnBuildProgress;
        clock.SetVisible(true);
        if (fill>1 || fill<0) clock.SetVisible(false);
        else {
            clock.style.fill=fill;
            clock.style.color=0xffffff00u;
        }
    }
    return allowed;
}

bool Cooling(const Units& units,const std::string& id,const Frame& frame,Element& clock) {
    bool enabled=!units.empty();
    int latest=0,duration=0;
    for (auto* unit:units) {
        auto* other=unit->FindAbility(id);
        if (!other) continue;
        auto& bp=*other->mBlueprint;
        if (bp.mCommandType==EACT_Toggle && !other->mEnabled) enabled=false;
        if (other->mState!=EAST_InCooldown) continue;
        enabled=false;
        if (other->mCooldownTick>latest) {
            latest=other->mCooldownTick;
            duration=int(bp.mCooldown);
        }
    }
    if (duration>0) {
        const float age=((float(frame.tick)+frame.fraction)*.1f-float(latest/10))/float(duration);
        if (age<=1.f) {
            clock.style.fill=std::clamp(1.f-age,0.f,1.f);
            clock.style.color=0xffff0000u;
            clock.SetVisible(true);
        }
    }
    return enabled;
}
} // namespace

int HudAbilitySlots::Preferred(const HudCommandScene& layout,const std::string& name) {
    if (!LuaIsTable(layout.orders)) return -1;
    auto entry=LuaRawField(layout.orders,name.c_str());
    if (!LuaIsTable(entry)) return -1;
    auto value=LuaRawField(entry,"preferredSlot");
    if (!value.Push()) return -1;
    float index=float(lua_tonumber(value.State(),-1))-7.f;
    lua_pop(value.State(),1);
    return index>=0 && index<8?int(index):-1;
}

void HudAbilitySlots::Update(HudCommandScene& layout,const Units& units,const Frame& frame,
                             bool keepIcons,const std::function<void(Element&)>& refresh) {
    Gather(layout,units);
    if (layout.abilities.empty() || !layout.panel.scene) return;
    auto& panel=*layout.panel.scene;
    auto set=[&](Element& button,bool enabled) {
        button.enabled=enabled;
        if (refresh) refresh(button);
    };
    if (!keepIcons) for (unsigned i=0;i<owners.size();++i) {
        auto key="orders_abil_0"+std::to_string(i+1);
        auto* button=panel.Find(key.c_str());
        owners[i]=nullptr;
        if (!button || button->userData==1) continue;
        button->userData=0;
        Textures(*button,nullptr,refresh);
        set(*button,false);
    }
    for (unsigned j=0;j<layout.abilities.size();++j) {
        auto& ability=layout.abilities[j];
        auto& bp=*ability.mBlueprint;
        const auto& id=bp.mBlueprintId;
        int first=Preferred(layout,id);
        if (first<0 || (!ability.mEnabled && !bp.mShowCmdButtonWhenDisabled)) continue;
        if (!layout.buttons[first].empty()) first=0;
        for (unsigned i=unsigned(first);i<owners.size();++i) {
            auto key="orders_abil_0"+std::to_string(i+1);
            auto* button=panel.Find(key.c_str());
            if (!button || button->userData==1 || (owners[i] && !(keepIcons && owners[i]==&bp))) continue;
            auto* clock=panel.Find(("sb_"+key).c_str());
            if (!clock) continue;
            clock->SetVisible(false);
            if (!keepIcons) {
                owners[i]=&bp;
                Textures(*button,&bp,refresh);
            }
            const bool paid=HudCommandCost::Affordable("",&bp,nullptr,unsigned(units.size()),frame.stored);
            set(*button,false);
            bool allowed=true,blocked=false;
            if (command::Find(layout.names,id.c_str())<layout.names.size()) {
                if (units.size()==1) {
                    auto* unit=units.front();
                    blocked=unit->mUnitVariable.mUnknown04[2]!=0;
                    allowed=Building(*unit,i,*clock);
                }
            } else {
                // The executable indexes the unfiltered ID list here.
                allowed=Cooling(units,layout.available[j].mName,frame,*clock);
            }
            if (allowed)
                set(*button,paid && !blocked && ability.CanActivate(frame.tick) && ability.mEnabled &&
                    (!frame.noRush || bp.mCanUseDuringNoRush) && (!frame.escaped || id!="escapepod"));
            break;
        }
    }
}
} // namespace Moho::ui
