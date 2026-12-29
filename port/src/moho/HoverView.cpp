#include "HoverView.h"
#include "ArmyVariableData.h"
#include "ConsoleVariables.h"
#include "ConstructionTip.h"
#include "Disk.h"
#include "HoverBox.h"
#include "GameHud.h"
#include "HoverInfo.h"
#include "HudTooltip.h"
#include "LuaTable.h"
#include "Localization.h"
#include "UserFrame.h"
#include "UserEntityInsert.h"
#include "VirtualFileSystem.h"

namespace Moho::ui {
namespace {
bool showConstruction=true;
std::string Suffix(int n) { return "_g"+std::to_string(n); }
} // namespace

void RegisterTooltipSettings() {                                             // 0x10907b0
    static TConVar<bool> variable{Console::Get(),"ui_showconstructionttip","",showConstruction};
}

struct HoverView::Panels {
    HudTooltipHost host;
    HudTooltip tooltip{host};
    Element* slot=nullptr;
    ObjectiveController controls;
    HoverBoxHost boxHost;
    HoverBox box;
    explicit Panels(LuaObject& env):box(boxHost,controls,env) {}
};

HoverView::HoverView(lua_State* state,UserOrderContext& client,UserFrameReceiver& receiver,GameHud& owner)
    : L(state),orders(client),frame(receiver),hud(owner),panels(std::make_unique<Panels>(experience)) {
    panels->boxHost.lua=state;
    panels->boxHost.frames=&receiver;
    auto& host=panels->host;
    host.lua=state;
    host.frames=&receiver;
    host.measure=[&owner](const Element& item,const char* text) {
        return owner.Painter().Width(item.style.font,text);
    };
}

HoverView::~HoverView()=default;
HoverBox& HoverView::Boxes() { return panels->box; }
HudTooltip& HoverView::Tooltip() { return panels->tooltip; }

const std::string& HoverView::Error() const { return error.empty()?hud.Painter().Error():error; }

const Element* HoverView::Find(const char* name) const {
    if (auto* e=hover.Find(name)) return e;
    return tip.Find(name);
}

void HoverView::Resize(int w,int h) {
    width=w;
    height=h;
    hover.Arrange(w,h);
    tip.Arrange(w,h);
}

bool HoverView::Load(int w,int h) {
    error.clear();
    width=w;
    height=h;
    auto& painter=hud.Painter();
    Tooltip().Shutdown();
    Boxes().Shutdown();
    panels->slot=nullptr;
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
    Boxes().Attach(hover);
    Boxes().Show(false);
    if (!LuaIsTable(LuaRawField(experience,"Experience"))) {
        error="Missing Experience table for pc_hover_box";
        return false;
    }
    Tooltip().Attach(tip);
    RegisterTooltipSettings();
    return true;
}

bool HoverView::Units(UserUnit* unit,bool thumbnail) {
    group=0;
    if (!unit) {
        Boxes().Request(false);
        return true;
    }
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
    auto data=HoverInfo::Describe(unit,thumbnail,owned,experience,cargo,Boxes().iconRoot);
    if (!data.group) {
        Boxes().Request(false);
        return true;
    }
    group=data.group;
    auto* icon=Boxes().SetDesktop(data);
    if (!icon) return false;
    icon->visible=!DISK_GetFileSystem()->Resolve(data.icon.c_str()).empty();
    if (icon->visible) {
        icon->style.textures[0]=data.icon;
        if (!hud.Painter().Prepare(*icon)) return false;
    }
    Boxes().Request(true);
    return true;
}

bool HoverView::Slot(int x,int y) {
    auto& panel=Tooltip();
    // A controller or objective can display another group in the same
    // scene before this draw. Leave that request and its frame timer alone.
    if (panel.requested && panel.group!=panels->slot) return true;
    panels->slot=nullptr;
    if (!showConstruction || !hud.ProductionVisible()) return false;
    auto slot=hud.Production().Hover(x,y);
    using Kind=ConstructionBar::Kind;
    if (!slot.control || !slot.blueprint ||
        (slot.kind!=Kind::ConstructUnit && slot.kind!=Kind::SelectCargo)) return false;
    auto builders=construction::Builders(orders);
    if (builders.empty()) return false;
    auto focus=frame.FocusArmy();
    if (focus>=orders.armies.size() || !orders.armies[focus]) return false;
    auto& stored=orders.armies[focus]->mEconomy.mValues[0];
    auto data=ConstructionTip::Describe(L,builders,*slot.blueprint,stored);

    panel.SetBuild(data,hud.Painter().Color("build_need_resources",0xffff0000));
    auto* anchor=hud.Find("buildbar_bg");
    auto r=ConstructionTip::Position(slot.control->rect,anchor?&anchor->rect:nullptr,panel.current.bounds);
    panel.Move(*slot.control,r.x0-slot.control->rect.x0,r.y0-slot.control->rect.y0);
    panels->slot=panel.group;
    panel.Show(true);
    return true;
}

bool HoverView::DrawUnitCard(PrimBatcher& batch,int x,int y,UserUnit* worldHover,bool worldFocused) {
    group=0;
    if (hud.MenuVisible() || hud.ConfirmingExit()) {
        Boxes().Show(false);
        Tooltip().Show(false);
        return true;
    }
    auto& groups=hud.Groups();
    groups.Hover(hud.SelectionVisible()?groups.Hit(x,y):SelectionBar::Action{});
    // 0xc1ae20 applies the world focus gate to both the picked unit and
    // the selection fallback. A portrait still highlights without a card.
    auto* target=worldHover?worldHover:groups.Tooltip();
    if (!Units(worldFocused?target:nullptr,!worldHover)) return false;
    if (!Slot(x,y)) Tooltip().Show(false);
    ScenePainter::State state{width,height,nullptr,nullptr,{}};
    return !hover.visible || hud.Painter().Draw(batch,hover,state);
}

bool HoverView::DrawTooltip(PrimBatcher& batch) {
    ScenePainter::State state{width,height,nullptr,nullptr,{}};
    return !tip.visible || hud.Painter().Draw(batch,tip,state);
}

} // namespace Moho::ui
