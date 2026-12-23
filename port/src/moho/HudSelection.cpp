#include "HudSelection.h"
#include "ConstructionCatalog.h"
#include "HudCommandInput.h"
#include "HudTooltip.h"
#include "UISceneConsole.h"
#include "UISceneNavigation.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"

namespace Moho::ui {
namespace {
constexpr const char* alias="hud_selection";
constexpr const char* actions[]{
    "SelScrollLeft","SelScrollRight","SelUnitButton","ShowToolTipSel","HideToolTipSel"
};
constexpr const char* parts[]{"unsel","sel","sel_abil","abil_minimized","abil","abil_button",
                              "icon_sel","icon","count_sel","count"};
void Visible(Element* e,bool shown) { if (e) e->SetVisible(shown); }
void CountLabel(Element* label,std::size_t size) {
    if (label) {
        label->style.text=std::to_string(size);
        label->style.localize=false;
    }
}
}

HudSelectionHost::HudSelectionHost(HudControllerHost& owner):hud(&owner) {
    navigation=&owner.scenes.ticks.navigation;
    load=[&owner](const char* key,const char* file){return owner.scenes.stack.Load(key,file);};
    remove=[&owner](const char* key){owner.scenes.stack.Remove(key);};
}
HudSelection::HudSelection(HudSelectionHost& context,SelectionBar& buttons):host(context),bar(buttons) {}
HudSelection::~HudSelection() { Shutdown(); }
bool HudSelection::Initialize() {
    Shutdown();
    auto* scene=host.load?host.load(alias,alias):nullptr;
    if (scene) Bind(*scene,true);
    return panel!=nullptr;
}
void HudSelection::Attach(Scene& scene) {
    if (panel==&scene) return;
    Shutdown();
    Bind(scene,false);
}
void HudSelection::Bind(Scene& scene,bool take) {
    owned=take;
    panel=&scene;
    if (host.hud) host.hud->selection.scene=panel;
    lease=std::make_shared<Lease>(Lease{this});
    host.transitions.SetVisible(scene,false);
    if (!panel || !host.hud) return;
    auto& hud=*host.hud;
    auto& table=hud.scenes.actions;
    for (auto id:{ScrollLeft,ScrollRight,Unit,Enter,Leave}) {
        auto n=table.Size();
        table.Bind(actions[id],[weak=std::weak_ptr<Lease>(lease),id]
                    (Element& item,const MauiEvent& event,const std::string&){
            auto lock=weak.lock();
            if (!lock || !lock->owner) return false;
            lock->owner->Dispatch(id,item,event);
            return true;
        });
        if (n!=table.Size()) bound|=1u<<id;
    }
    if (!hud.controller) return;
    for (unsigned i=0;i<rows.size();++i) {
        std::string prefix=std::to_string(i+1)+"_";
        for (unsigned k=0;k<Parts;++k)
            rows[i][k]=scene.Find((prefix+parts[k]).c_str());
    }
    Visible(scene.Find("g_nav_buttons"),false);
    auto* right=scene.Find("nav_right");
    auto* last=rows.back()[Highlight];
    if (right && last) inset=last->rect.x1-right->rect.x0;
    Show(true);
}
void HudSelection::Shutdown() {
    if (!panel) return;
    lease->owner=nullptr;
    lease.reset();
    if (host.hud) {
        auto& hud=*host.hud;
        for (auto id:{ScrollLeft,ScrollRight,Unit,Enter,Leave})
            if (bound&(1u<<id)) hud.scenes.actions.Unbind(actions[id]);
        if (hud.selection.scene==panel) hud.selection.scene=nullptr;
        for (auto& row:rows) for (auto* e:row) if (e) hud.scenes.textures.Forget(*e);
    }
    bound=0;
    if (navigating && host.navigation) *host.navigation=false;
    rows={};
    navigating=false;
    panel=nullptr;
    inset=0;
    selected=first=0;
    // Hover and hit-test results must not retain the previous scene's widgets.
    bar.hover.Set(nullptr);
    bar.slots={};bar.arrows={};bar.offset=0;
    bar.groups.clear();
    bool release=owned;
    owned=false;
    if (release && host.remove) host.remove(alias);
}

void HudSelection::Show(bool state) {
    if (!panel) return;
    if (host.hud) host.hud->selection.requested=state;
    bool visible=state && (!host.hud || !host.hud->hidden);
    host.transitions.SetVisible(*panel,visible);
    if (visible && host.Controller()) Refresh();
}
bool HudSelection::Refresh() {
    return !panel || !host.client || Refresh(host.client->Selected());
}
bool HudSelection::Refresh(const UserSelection& selection) {
    if (!panel) return true;
    if (!host.Controller()) {
        bool allowed=!host.client || construction::Builders(*host.client,selection,false).empty();
        bool show=bar.Rebuild(selection,allowed);
        bool painted=!show || bar.Paint(*panel,host.painter);
        Show(show);
        return painted;
    }
    bar.Rebuild(selection,true);
    // The game's controller uses the ten-entry PC boundary for this reset.
    if (std::uint64_t(selected)+10>selection.size()) selected=first=0;
    PaintController();
    if (selection.empty()) StopNavigation();
    return true;
}

void HudSelection::StartNavigation() {
    if (!panel || !host.Controller()) return;
    if (host.navigation) *host.navigation=true;
    Visible(panel->Find("g_nav_buttons"),true);
    navigating=true;
    selected=0;
    PaintController();
}
void HudSelection::StopNavigation() {
    if (!panel || !host.Controller()) return;
    if (host.navigation) *host.navigation=false;
    Visible(panel->Find("g_nav_buttons"),false);
    navigating=false;
    PaintController();
}
void HudSelection::Move(bool right) {
    if (!panel || selected<first || selected-first>=rows.size()) return;
    unsigned i=selected-first;
    auto* from=panel->Find(("selectbar_slot_"+std::to_string(i+1)).c_str());
    auto* target=Navigate(from,3,right?1:-1,0,180.f,2,false);
    if (!target || target->selectionIndex<0) return;
    unsigned next=unsigned(target->selectionIndex)+first;
    if (next>=bar.GroupCount()) return;
    if (from==target) {
        if (!i && first) --first;
        else if (i==5 && selected+1<bar.GroupCount()) ++first;
    }
    selected=first+unsigned(target->selectionIndex);
    PaintController();
}

void HudSelection::SetImage(Element* item,const std::string& path) {
    if (!item) return;
    auto& ui=host.hud->scenes;
    item->style.image.SetTexture(*item,ui.host.device,path.c_str(),&ui.textures);
}
std::string HudSelection::CommandIcon(unsigned command) {
    if (host.commandIcon) return host.commandIcon(command);
    return host.orders?HudCommandInput::Icon(*host.orders,command):std::string{};
}

void HudSelection::PaintController() {
    if (!panel || !host.Controller()) return;
    for (unsigned i=0;i<rows.size();++i) {
        auto& row=rows[i];
        if (first>=bar.GroupCount() || i>=bar.GroupCount()-first) {
            for (auto* e:row) Visible(e,false);
            continue;
        }
        auto& group=bar.groups[first+i];
        HudUnitCommand last;
        bool mixed=false;
        if (host.command) for (auto& entry:group.units) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
            if (!unit) continue;
            auto current=host.command(*unit);
            if (last.command!=0x80000000u &&
                (last.command!=current.command || last.ability.mName!=current.GetAbility().mName))
                mixed=true;
            if (current.command!=0x80000000u) last=std::move(current);
        }
        bool any=last.command!=0x80000000u;
        auto path=std::string("/textures/ui/common/icons/hud/units/")+group.blueprint->mBlueprintId+".dds";
        if (navigating && selected==first+i) {
            Visible(row[Normal],false);
            Visible(row[Icon],false);
            Visible(row[Count],false);
            Visible(row[Minimized],false);
            Visible(row[HighlightIcon],true);
            SetImage(row[HighlightIcon],path);
            Visible(row[HighlightCount],true);
            CountLabel(row[HighlightCount],group.units.size());
            if (any) {
                Visible(row[Order],true);
                // The mixed-order image is written into the normal icon
                // even though the highlighted icon is the visible one.
                if (mixed) SetImage(row[Icon],"/textures/ui/common/icons/hud/units/360_sd_mixed_u.dds");
                else SetImage(row[Order],CommandIcon(last.command));
                Visible(row[OrderButton],true);
                Visible(row[HighlightOrder],true);
            } else {
                Visible(row[Highlight],true);
                Visible(row[HighlightOrder],false);
            }
        } else {
            Visible(row[Normal],true);
            Visible(row[Count],true);
            CountLabel(row[Count],group.units.size());
            Visible(row[Icon],true);
            SetImage(row[Icon],path);
            Visible(row[Highlight],false);
            Visible(row[HighlightOrder],false);
            Visible(row[Order],false);
            Visible(row[OrderButton],false);
            Visible(row[HighlightIcon],false);
            Visible(row[HighlightCount],false);
            Visible(row[Minimized],any);
        }
        auto* right=panel->Find("nav_right");
        if (right && row[Normal]) {
            auto r=right->rect;
            auto x=row[Normal]->rect.x1-inset;
            right->SetRect({x,r.y0,x+(r.x1-r.x0),r.y1},true);
        }
    }
}

void HudSelection::Submit(const UserSelection& members) {
    if (host.submit) host.submit(members,true);
    else if (host.client) host.client->Select(members,true);
}
void HudSelection::Confirm() {
    if (selected<bar.GroupCount() && (host.client || host.submit)) {
        auto members=bar.groups[selected].units;
        Submit(members);
    }
    StopNavigation();
}

void HudSelection::Dispatch(Id id,Element& control,const MauiEvent& e) {
    if (id==ScrollLeft || id==ScrollRight) {
        if (bar.Scroll(id==ScrollLeft?-1:1)) bar.Paint(*panel,host.painter);
        return;
    }
    if (control.selectionIndex<0) return;
    unsigned slot=unsigned(control.selectionIndex),index=Selected()+slot;
    if (index>=bar.GroupCount()) return;
    auto& group=bar.groups[index];
    if (id==Enter || id==Leave) {
        auto* firstUnit=group.units.empty()?nullptr:group.units.begin()->second.Get();
        bar.hover.Set(id==Enter?firstUnit:nullptr);
        return;
    }
    bool right=!host.Controller() && e.keyCode==3;
    UserSelection members;
    if (!host.Controller() && slot<bar.Slots().size())
        members=bar.Members(bar.Slots()[slot],right);
    else for (auto& g:bar.groups)
        if ((&g==&group)!=right)
            for (auto& entry:g.units) if (auto* unit=entry.second.Get()) members.try_emplace(unit,unit);
    Click(members,right);
}
bool HudSelection::Activate(const SelectionBar::Action& a,bool rightClick) {
    if (!panel || !panel->visible || host.Controller()) return false;
    using Kind=SelectionBar::Kind;
    if (a.kind==Kind::SelScrollLeft || a.kind==Kind::SelScrollRight) {
        if (!bar.Scroll(a.kind==Kind::SelScrollLeft?-1:1)) return false;
        return bar.Paint(*panel,host.painter);
    }
    if (a.kind!=Kind::SelUnitButton || !a.index || a.index>bar.Slots().size() || !a.blueprint)
        return false;
    auto& slot=bar.Slots()[a.index-1];
    if (!slot.control || slot.control!=a.control || slot.blueprint!=a.blueprint) return false;
    Click(bar.Members(a,rightClick),rightClick);
    return true;
}
void HudSelection::Click(const UserSelection& members,bool right) {
    auto keep=lease;
    if (right && host.hud && host.hud->tooltip) host.hud->tooltip->Show(false);
    if (keep->owner && host.sound) host.sound(right?"SC2/SC2/Interface/HUD/snd_UI_HUD_Generic_deselection_Click":
                                   "SC2/SC2/Interface/HUD/snd_UI_HUD_Generic_Click");
    if (keep->owner) Submit(members);
}
} // namespace Moho::ui
