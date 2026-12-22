#include "HoverView.h"
#include "ArmyVariableData.h"
#include "ConsoleVariables.h"
#include "ConstructionTip.h"
#include "Disk.h"
#include "DoScript.h"
#include "GameHud.h"
#include "HoverInfo.h"
#include "LuaTable.h"
#include "UserFrame.h"
#include "UserEntityInsert.h"
#include "VirtualFileSystem.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
bool showConstruction=true;
std::string Display(std::string s) {
    // Retain the authored fallback when the UI has no translation.
    if (s.compare(0,5,"<LOC ")==0) {
        auto i=s.find('>');
        if (i!=std::string::npos) s.erase(0,i+1);
    }
    return s;
}
std::string Suffix(int n) { return "_g"+std::to_string(n); }
} // namespace

void RegisterTooltipSettings() {                                             // 0x10907b0
    static TConVar<bool> variable{Console::Get(),"ui_showconstructionttip","",showConstruction};
}

HoverView::HoverView(lua_State* state,UserOrderContext& client,UserFrameReceiver& receiver,GameHud& owner)
    : L(state),orders(client),frame(receiver),hud(owner) {}

const std::string& HoverView::Error() const { return error.empty()?hud.Painter().Error():error; }

const Element* HoverView::Find(const char* name) const {
    if (auto* e=hover.Find(name)) return e;
    return tip.Find(name);
}

bool HoverView::Load(int w,int h) {
    error.clear();
    width=w;
    height=h;
    auto& painter=hud.Painter();
    if (!painter.Load(hover,L,"hover_box",w,h) || !painter.Load(tip,L,"hud_tip",w,h)) return false;
    hover.visible=tip.visible=false;
    group=0;
    for (int i=1;i<=6;++i) {
        auto suffix=Suffix(i);
        for (auto* name:{"hoverunit","label_name","label_casual","health","health_bar","label_health","icon"}) {
            if (hover.Find((name+suffix).c_str())) continue;
            error="Missing pc_hover_box control "+(name+suffix);
            return false;
        }
    }
    for (auto* name:{"ttip_build_simple","ttip_bg","ttip_label","ttip_simple","ttip_large",
                     "g_x_button","ttip_build_simple_title","ttip_build_simple_role",
                     "ttip_build_simple_energy","ttip_build_simple_mass","ttip_build_simple_time"}) {
        if (tip.Find(name)) continue;
        error=std::string("Missing pc_hud_tip control ")+name;
        return false;
    }
    lua_newtable(L);
    LuaReference env(L,-1);
    experience=LuaObject(L,-1);
    lua_pop(L,1);
    if (!DoScript(L,"/lua/sim/Experience.lua",&env) ||
        !LuaIsTable(LuaRawField(experience,"Experience"))) {
        error="Missing Experience table for pc_hover_box";
        return false;
    }
    RegisterTooltipSettings();
    return true;
}

bool HoverView::Units(UserUnit* unit,bool thumbnail) {
    hover.visible=false;
    group=0;
    if (!unit) return true;
    unsigned army=(unit->mId.value>>20)&255;
    bool owned=army==frame.FocusArmy() && army<orders.armies.size() && orders.armies[army];
    std::vector<const UserUnit*> cargo;
    if (owned && !thumbnail && unit->mAttachmentCount) {
        auto it=frame.Entries().find(unit->mId.value);
        if (it!=frame.Entries().end() && it->second.object.get()==unit) {
            const auto& attachments=it->second.data.mAttachments;
            for (std::size_t i=0;i<attachments.size();++i) {
                auto* entity=FindUserAttachment(orders.entities,attachments,i);
                cargo.push_back(entity ? entity->ToUserUnit() : nullptr);
            }
        }
    }
    auto data=HoverInfo::Describe(unit,thumbnail,owned,experience,cargo);
    if (!data.group) return true;
    group=data.group;
    for (int i=1;i<=6;++i)
        hover.Find(("hoverunit"+Suffix(i)).c_str())->SetVisible(i==group);

    auto suffix=Suffix(group);
    auto find=[&](const std::string& key) { return hover.Find((key+suffix).c_str()); };
    auto visible=[&](const std::string& key,bool value) {
        if (auto* item=find(key)) item->SetVisible(value);
    };
    auto text=[&](const char* key,const std::string& value) {
        if (auto* item=find(key)) item->style.text=value;
    };
    auto bar=[&](const char* key,float value) {
        if (auto* item=find(key)) item->style.fill=value;
    };
    visible("health",data.health);
    visible("shield",data.shield);
    visible("vet",data.veterancy);
    visible("label_devname",false);
    for (unsigned i=1;i<=5;++i) visible("vet_rank_"+std::to_string(i),i<=data.rank);
    text("label_name",Display(data.title));
    text("label_casual",Display(data.description));
    text("label_health",data.healthText);
    text("label_shield",data.shieldText);
    text("label_rank",data.rankText);
    text("label_mass",data.mass);
    text("label_energy",data.energy);
    text("label_research",data.research);
    text("label_count",data.count);
    bar("health_bar",data.healthFill);
    bar("shield_bar",data.shieldFill);
    bar("vet_bar",data.rankFill);

    auto* icon=find("icon");
    icon->visible=!DISK_GetFileSystem()->Resolve(data.icon.c_str()).empty();
    if (icon->visible) {
        icon->style.textures[0]=data.icon;
        if (!hud.Painter().Prepare(*icon)) return false;
    }
    hover.visible=true;
    return true;
}

void HoverView::Slot(int x,int y) {
    tip.visible=false;
    if (!showConstruction || !hud.ProductionVisible()) return;
    auto slot=hud.Production().Hit(x,y);
    using Kind=ConstructionBar::Kind;
    if (!slot.control || !slot.blueprint ||
        (slot.kind!=Kind::ConstructUnit && slot.kind!=Kind::SelectCargo)) return;
    auto builders=construction::Builders(orders);
    if (builders.empty()) return;
    auto focus=frame.FocusArmy();
    if (focus>=orders.armies.size() || !orders.armies[focus]) return;
    auto& stored=orders.armies[focus]->mEconomy.mValues[0];
    auto data=ConstructionTip::Describe(L,builders,*slot.blueprint,stored);

    const auto* group=data.titleOnly?"ttip_bg":"ttip_build_simple";
    auto* active=tip.Find(group);
    for (const auto* key:{"ttip_bg","ttip_build_simple","ttip_simple","ttip_large","g_x_button"})
        tip.Find(key)->SetVisible(tip.Find(key)==active);
    if (data.titleOnly) {
        tip.Find("ttip_label")->style.text=Display(data.title);
    } else {
        auto color=hud.Painter().Color("build_need_resources",0xffff0000);
        auto& mass=tip.Find("ttip_build_simple_mass")->style;
        auto& energy=tip.Find("ttip_build_simple_energy")->style;
        mass.text=data.mass;
        mass.color=data.shortMass?color:0xffffffffu;
        energy.text=data.energy;
        energy.color=data.shortEnergy?color:0xffffffffu;
        tip.Find("ttip_build_simple_time")->style.text=data.time;
        tip.Find("ttip_build_simple_title")->style.text=Display(data.title);
        tip.Find("ttip_build_simple_role")->style.text=Display(data.role);
    }
    auto* anchor=hud.Find("buildbar_bg");
    active->SetRect(ConstructionTip::Position(slot.control->rect,anchor?&anchor->rect:nullptr,
                                             active->rect),true);
    tip.visible=true;
}

bool HoverView::Draw(PrimBatcher& batch,int x,int y,UserUnit* worldHover,float) {
    hover.visible=tip.visible=false;
    group=0;
    if (hud.MenuVisible() || hud.ConfirmingExit()) return true;
    auto& groups=hud.Groups();
    groups.Hover(hud.SelectionVisible()?groups.Hit(x,y):SelectionBar::Action{});
    if (!Units(worldHover?worldHover:groups.Tooltip(),!worldHover)) return false;
    Slot(x,y);
    ScenePainter::State state{width,height,nullptr,nullptr,{}};
    auto& painter=hud.Painter();
    return (!hover.visible || painter.Draw(batch,hover,state)) &&
           (!tip.visible || painter.Draw(batch,tip,state));
}

} // namespace Moho::ui
