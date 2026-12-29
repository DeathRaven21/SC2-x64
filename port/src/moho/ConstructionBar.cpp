#include "ConstructionBar.h"
#include "ConstructionCargo.h"
#include "ConstructionKeys.h"
#include "SimVectorInsert.h"
#include "UserLuaConsole.h"
#include "UserFrame.h"
#include "Localization.h"
#include "UISceneDraw.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include "gpg/Str.h"
#include <algorithm>
#include <string>

namespace Moho::ui {
namespace {
using Tab=ConstructionTab;
using Units=UserOrderContext::Units;

std::string Caption(lua_State* L,Tab tab) {
    // Shipping construction_menu entries (0xbd4770), including their
    // English fallback for UI states which have no localization table.
    const char* key="";
    switch (tab) {
    case Tab::Basic: key="<LOC construction_basic_units>BASIC"; break;
    case Tab::Advanced: key="<LOC construction_advanced_units>ADVANCED"; break;
    case Tab::Experimental: key="<LOC construction_experimentals>EXPERIMENTALS"; break;
    case Tab::Units: key="<LOC construction_units>UNITS"; break;
    case Tab::Upgrades: key="<LOC construction_upgrade>ADD-ONS"; break;
    case Tab::Storage: key="<LOC construction_storage>STORAGE"; break;
    default: return {};
    }
    std::string label=L ? LOC(L,key) : key;
    if (label.compare(0,5,"<LOC ")==0) {
        auto end=label.find('>');
        if (end!=std::string::npos) label.erase(0,end+1);
    }
    return label;
}

std::string Icon(const RUnitBlueprint& unit) {
    return "/textures/ui/common/icons/hud/pc_units/"+unit.mBlueprintId+".dds";
}

} // namespace

const char* construction::Domain(const RUnitBlueprint& unit) {
    const char* domain=nullptr;
    const auto& physics=unit.mPhysics;
    // 0xbd330d..0xbd33d1 applies the build-layer override after movement.
    if (physics.mBuildOnLayerCaps&1) domain="land";
    else if (physics.mBuildOnLayerCaps&16) domain="air";
    else if (physics.mBuildOnLayerCaps&14) domain="sea";
    else switch (physics.mMotionType) {
    case RULEUMT_Land: case RULEUMT_Amphibious:
    case RULEUMT_AmphibiousFloating: case RULEUMT_Hover: domain="land"; break;
    case RULEUMT_Air: domain="air"; break;
    case RULEUMT_Water: domain="sea"; break;
    default: break;
    }
    return domain;
}

namespace {
void Background(Element& button,const char* domain) {
    // 0xbd2d53 and 0xbd3383 both use the 54 px image under 10_7.
    constexpr auto empty="/textures/ui/common/pc/10_7/ingame/slot_bgs/empty.dds";
    // The tray reuses slots across tabs and builders. A disabled module's
    // cached image would hide all four new button states on the next tab.
    auto& images=button.style.textures;
    button.style.image.sheet.reset();
    images[8].clear();
    for (unsigned k=0;k<4;++k) images[k]=empty;

    if (!domain) return;
    std::string path="/textures/ui/common/pc/10_7/ingame/slot_bgs/";
    path+=domain;
    images[0]=path+"_u.dds";
    images[1]=path+"_o.dds";
    images[2]=path+"_w.dds";
}

// A queued module is gray, a completed one uses the normal checkmark.
// Keep the choice enabled while any factory still needs the module.
bool Acquired(const Units& units,const RUnitBlueprint& bp,bool& pending) {
    for (auto* unit:units) {
        bool found=false;
        if (unit->mQueue) for (auto& link:unit->mQueue->Commands()) {
            auto* command=link.Get();
            if (command && command->mConstant.mBlueprint==&bp) {
                pending=found=true;
                break;
            }
        }
        if (!found && construction::CanUpgrade(*unit,bp.mBlueprintId)) return false;
    }
    return true;
}

} // namespace

namespace construction {

bool CanUpgrade(const UserUnit& unit,const std::string& name) {
    auto target=gpg::STR_ToLower(name.c_str());
    for (const auto& item:unit.mUnitVariable.mUpgrades)
        if (gpg::STR_ToLower(item.mName.c_str())==target) return !item.mUnknown00;
    return false;
}

Strip BuildStrip(UserOrderContext& client,const Units& units,ConstructionTab tab,unsigned offset) {
    Strip result{};
    if (units.empty()) return result;
    auto choices=Options(client,units.front());
    Sort(choices);
    result.count=unsigned(choices.size());
    // 0xbd30bb uses the offset in the sorted input before filtering by tab.
    if (result.count>result.items.size())
        result.offset=std::min(offset,result.count-unsigned(result.items.size()));
    unsigned index=0;
    for (unsigned next=result.offset;next<result.count && index<result.items.size();++next) {
        auto* bp=choices[next];
        if (!Accepts(tab,*bp)) continue;
        auto& item=result.items[index++];
        item.blueprint=bp;
        item.domain=Domain(*bp);
        item.module=Category(*bp,"UPGRADEMODULE");
        if (item.module) item.acquired=Acquired(units,*bp,item.pending);
    }
    return result;
}

// 0xbd7672..0xbd7b36 groups only consecutive production commands,
// retaining the final command ID for ContextQueueAction.
std::vector<Group> ProductionGroups(UserUnit& unit) {
    std::vector<Group> groups;
    auto* queue=unit.mAlternateQueue ? unit.mAlternateQueue.get() : unit.mQueue.get();
    if (queue) for (const auto& link:queue->Commands()) {
        auto* cmd=link.Get();
        if (!cmd || (cmd->Type()!=UNITCOMMAND_BuildFactory &&
                     cmd->Type()!=UNITCOMMAND_BuildMobile)) continue;
        auto* bp=cmd->mConstant.mBlueprint ? cmd->mConstant.mBlueprint->AsUnit() : nullptr;
        if (!bp) continue;
        if (!groups.empty() && groups.back().blueprint==bp) {
            groups.back().count=int(unsigned(groups.back().count)+unsigned(cmd->Count()));
            groups.back().last=cmd->mConstant.mId;
        } else {
            auto& data=cmd->mVariable;
            SimVectorInsert<16>(groups,groups.size(),Group{bp,cmd->Count(),cmd->mConstant.mId,
                data.mUnknown68==0 && data.mUnknown6C==0});
        }
    }
    return groups;
}
} // namespace construction

bool ConstructionBar::PickTab(unsigned index) {
    if (!index || index>tabs.size() || tabs[index-1]==Tab::None) return false;
    selected=index;
    storageRefreshed=false;
    offset=0;
    return true;
}

bool ConstructionBar::Scroll(int delta) {
    auto limit=count>slots.size() ? count-unsigned(slots.size()) : 0u;
    auto next=unsigned(std::clamp(std::int64_t(offset)+delta,std::int64_t(0),std::int64_t(limit)));
    if (next==offset) return false;
    offset=next;
    return true;
}

ConstructionBar::Action ConstructionBar::Hit(int x,int y) const {
    auto a=Hover(x,y);
    return a.control && a.control->enabled ? a : Action{};
}

ConstructionBar::Action ConstructionBar::Hover(int x,int y) const {
    auto hit=[&](const Action& a) {
        // Owned and queued add-ons still show the cost and play the rollover.
        return a.control && (a.control->enabled || a.kind==Kind::ConstructUnit) && a.control->Hit(x,y);
    };
    for (const auto& a:controls) if (hit(a)) return a;
    for (const auto& a:slots) if (hit(a)) return a;
    for (const auto& a:queue) if (hit(a)) return a;
    return {};
}

bool ConstructionBar::Update(Scene& scene,ScenePainter& painter,UserOrderContext& client,float elapsed) {
    return Update(scene,painter,client,nullptr,nullptr,elapsed);
}

bool ConstructionBar::Update(Scene& scene,ScenePainter& painter,UserOrderContext& client,
                             const UserFrameReceiver* receiver,WorldOrderServices* services,float elapsed) {
    return Update(scene,painter,client,receiver,services,elapsed,nullptr);
}

bool ConstructionBar::Update(Scene& scene,ScenePainter& painter,UserOrderContext& client,
                             const UserFrameReceiver* receiver,WorldOrderServices* services,float,Scene* top) {
    slots={};
    queue={};
    controls={};
    auto units=construction::Builders(client);
    UserUnit* unit=units.empty()?nullptr:units.front();
    auto current=unit ? construction::Tabs(*unit,client.rules) : ConstructionTabs{};
    if (units.size()!=1 && current[1]==Tab::Storage) current[1]=Tab::None;
    unsigned id=unit ? unit->mId.value : ~0u;
    if (id!=builder || current!=tabs) {
        builder=id;
        storageRefreshed=false;
        tabs=current;
        selected=tabs[0]==Tab::None ? 0 : 1;
        offset=0;
    }
    scene.visible=unit && selected;
    if (!scene.visible) {
        count=0;
        if (top)
            if (auto* mode=top->Find("buildmode_bg")) mode->SetVisible(false);
        return true;
    }
    const auto tab=tabs[selected-1];
    auto find=[&](std::string name,bool visible) {
        auto* e=scene.Find(name.c_str());
        if (e) e->visible=visible;
        return e;
    };
    bool valid=true;
    auto image=[&](Element* e,const std::string& path) {
        if (!e || !e->visible) return;
        e->style.textures[0]=path;
        if (!painter.Prepare(*e)) valid=false;
    };
    for (unsigned i=0;i<tabs.size();++i) {
        const bool active=tabs[i]!=Tab::None;
        const auto n=std::to_string(i+1);
        const bool checked=i+1==selected;
        if (auto* button=find("rb_tab_"+n,active)) {
            button->userData=int(tabs[i]);
            button->checked=checked;
            if (active) controls[i]={Kind::ConstructionTabSelect,i+1,nullptr,-1,button};
        }
        if (auto* label=find("label_tab_"+n,active))
            label->style.text=Caption(client.view.lua,tabs[i]);
        image(find("arrow_tab_"+n,active),checked ?
              "/textures/ui/common/pc/frontend/common/arr_01_dn_o.dds":
              "/textures/ui/common/pc/frontend/common/arr_01_dn_d.dds");
        find("buildmode_tab"+n,false);
    }

    auto strip=construction::BuildStrip(client,units,tab,offset);
    count=strip.count;
    offset=strip.offset;
    std::vector<construction::CargoGroup> cargo;
    if (tab==Tab::Storage && receiver && services) {
        auto& entries=receiver->Entries();
        auto it=entries.find(builder);
        if (it!=entries.end() && it->second.object.get()==unit) {
            cargo=construction::Cargo(client,it->second.data.mAttachments,offset);
            for (std::size_t i=0;i<cargo.size();++i) {
                auto* bp=cargo[i].blueprint;
                strip.items[i]={bp,construction::Domain(*bp)};
            }
        }
    }
    auto arrow=[&](unsigned i,const char* name,Kind kind,bool enabled) {
        // PC 0xbd2c28 updates the enabled byte only. The stock desktop
        // layout hides these arrows even if all tabs together exceed ten
        // choices. Showing them exposes a second hit area above tab one.
        if (auto* e=scene.Find(name)) {
            e->enabled=enabled;
            if (e->visible) controls[i]={kind,0,nullptr,-1,e};
        }
    };
    arrow(3,"buildbar_leftarrow",Kind::StripNavigatePrevious,strip.Previous());
    arrow(4,"buildbar_rightarrow",Kind::StripNavigateNext,strip.Next());
    for (unsigned i=0;i<slots.size();++i) {
        const auto& item=strip.items[i];
        auto* bp=item.blueprint;
        const auto n=std::to_string(i+1);
        if (auto* button=find("buildbar_slot"+n,bp)) {
            Background(*button,item.domain);
            button->enabled=!item.acquired;
            if (bp) {
                auto kind=tab==Tab::Storage ? Kind::SelectCargo : Kind::ConstructUnit;
                slots[i]={kind,i+1,bp,-1,button};
                if (!painter.Prepare(*button)) valid=false;
            }
        }
        auto* icon=find("buildbar_slot"+n+"_unit",bp);
        if (bp) image(icon,Icon(*bp));
        const bool marked=i<cargo.size() && cargo[i].Marked(*services);
        // 0xbd345f hides the whole checkbox, including its child image.
        // Only the all-builders branch at 0xbd35fe brings it back.
        find("addon_checkbox_"+n,item.acquired || marked);
        image(find("addon_checkmark_"+n,item.acquired || marked),item.pending ?
              "/textures/ui/common/pc/frontend/common/checkmark_on_gray_u.dds":
              "/textures/ui/common/pc/frontend/common/checkmark_on_u.dds");
        if (auto* label=find("selectbar_countslot"+n,i<cargo.size());label && label->visible)
            label->style.text=std::to_string(cargo[i].count);
        find("buildmode_slot"+n,false);
        find("buildmode_slot"+n+"_bg",false);
    }

    construction::SlotNames names{};
    for (unsigned i=0;i<slots.size();++i)
        if (auto* bp=slots[i].blueprint) names[i]=bp->mBlueprintId.c_str();
    auto* data=client.view.lua;
    if (data) {
        auto& ui=UserLuaConsole::Current();
        if (ui.Initialized()) data=ui.Get();
    }
    construction::BuildModeLabels(data,client.view.lua,scene,top,unit->mBlueprint->mBlueprintId.c_str(),names);
    // The storage action refreshes the strip (0xbd5570 -> 0xbd2a90)
    // after build-mode labels were cleared. Showing each occupied slot
    // restores its number plate, even with no hotkey text assigned.
    if (tab==Tab::Storage && storageRefreshed)
        for (unsigned i=0;i<cargo.size();++i)
            if (auto* label=scene.Find(("buildmode_slot"+std::to_string(i+1)).c_str()))
                label->SetVisible(true);

    auto groups=units.size()==1 ? construction::ProductionGroups(*unit) : std::vector<construction::Group>{};
    bool factory=unit->HasCategory(client.rules,"FACTORY");
    bool pause=factory || unit->HasCategory(client.rules,"ENGINEER");
    find("g_buildqueue",pause || !groups.empty());
    find("queuebar_bg",pause || !groups.empty());
    auto toggle=[&](unsigned i,const char* name,Kind kind,bool UserUnit::*flag) {
        if (auto* e=find(name,kind==Kind::PauseConstruction ? pause : factory)) {
            e->checked=std::all_of(units.begin(),units.end(),[&](auto* u){return u->*flag;});
            if (e->visible) controls[i]={kind,0,nullptr,-1,e};
        }
    };
    toggle(5,"repeat_queue",Kind::RepeatQueue,&UserUnit::mFlag220);
    toggle(6,"pause_queue",Kind::PauseConstruction,&UserUnit::mFlag221);
    for (unsigned i=0;i<queue.size();++i) {
        auto* group=i<groups.size() ? &groups[groups.size()-1-i] : nullptr;
        const auto n=std::to_string(i+1);
        auto* button=find("buildqueue_"+n,group);
        auto* icon=find("buildqueue_uniticon"+n,group);
        auto* label=find("buildqueue_count"+n,group);
        if (!group) continue;
        if (button) queue[i]={Kind::ContextQueueAction,i+1,group->blueprint,group->last,button};
        image(icon,Icon(*group->blueprint));
        if (icon) {
            icon->userData=group->last;
            icon->style.color=group->red ? 0xffff0000u : 0xffffffffu;
        }
        if (label) label->style.text=std::to_string(group->count);
    }
    return valid;
}
} // namespace Moho::ui
