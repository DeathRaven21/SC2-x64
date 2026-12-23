#include "HudTooltip.h"
#include "ConstructionTip.h"
#include "Localization.h"
#include "UISceneConsole.h"
#include "UISceneDraw.h"
#include "UILabelLines.h"
#include "UserFrame.h"

namespace Moho::ui {
namespace {
constexpr const char* alias="hud_tip";
constexpr const char* action="CloseRequest";
constexpr const char* costNames[]{
    "ttip_build_simple_title","ttip_build_simple_role","ttip_build_simple_mass",
    "ttip_build_simple_energy","ttip_build_simple_time","costicon_mass","costicon_energy","costicon_time"
};

ObjectiveTooltip::Placement LayoutOf(const Element* item) {
    if (!item) return {};
    return {item->rect,item->mUnknown18,item->mUnknown1C,item->rotation};
}
void Caption(Element* e,const std::string& text,unsigned color=0xffffffff,bool tint=false) {
    if (!e) return;
    e->style.text=text;
    e->style.localize=false;
    if (tint) e->style.color=color;
}
} // namespace

void HudTooltipHost::Attach(SceneRuntime& runtime,const ScenePainter* painter) {
    actions=&runtime.actions;
    load=[&runtime](const char* name,const char* file) { return runtime.stack.Load(name,file); };
    remove=[&runtime](const char* name) { runtime.stack.Remove(name); };
    if (painter) measure=[painter](const Element& e,const char* text) {
        return painter->Width(e.style.font,text);
    };
}

bool HudTooltip::Initialize() {
    if (started) return false;
    fade=0;
    requested=false;
    if (host.controller) {
        started=true;
        return true;
    }
    auto* tip=host.load?host.load(alias,alias):nullptr;
    if (!tip) return false;
    loaded=true;
    Attach(*tip);
    return true;
}

void HudTooltip::Attach(Scene& tip) {
    if (started) Shutdown();
    started=true;
    fade=0;
    requested=false;
    host.transitions.SetVisible(tip,false);
    Load(tip);
    background=LayoutOf(tip.Find("ttip_bg"));
    build=LayoutOf(tip.Find("ttip_build_simple"));
    simple=LayoutOf(tip.Find("ttip_simple"));
    closeButton=tip.Find("x_button");
    close=LayoutOf(closeButton);
    closeGroup=tip.Find("g_x_button");
    if (closeGroup) closeGroup->SetVisible(false);
    UseBackground();
    Bind();
}

void HudTooltip::Bind() {
    if (host.actions) host.actions->Bind(action,
        [this](Element&,const MauiEvent&,const std::string&) { return CloseRequest(); });
}

void HudTooltip::Shutdown() {
    if (!started) return;
    if (host.actions) host.actions->Unbind(action);
    if (loaded && host.remove) host.remove(alias);
    started=loaded=false;
    scene=nullptr;
    group=label=closeGroup=closeButton=nullptr;
    costs={};
}

void HudTooltip::Update(float elapsed) {
    if (!scene || !scene->visible) return;
    float next=fade+elapsed;
    opacity=fade=next<1.f?next:1.f;
}

void HudTooltip::Show(bool show) {
    if (!scene) return;
    requested=show;
    bool visible=show && !host.hidden && (!host.frames || !host.frames->UIHidden());
    host.transitions.SetVisible(*scene,visible);
    if (!visible) fade=0;
}

bool HudTooltip::CloseRequest() {
    Show(false);
    return true;
}

void HudTooltip::Move(const Control& anchor,int x,int y) {
    if (!group) return;
    const auto& r=current.bounds;
    int left=anchor.rect.x0+x,top=anchor.rect.y0+y;
    group->SetRect({left,top,left+(r.x1-r.x0),top+(r.y1-r.y0)},true);
    group->skipHit=true;
    if (closeButton) {
        // The hidden button also follows its saved inset. Its packed
        // transform is cleared, independently of the selected group.
        const auto& b=close.bounds;
        closeButton->rect={b.x0-r.x0+left,b.y0-r.y0+top,b.x1-r.x0+left,b.y1-r.y0+top};
        closeButton->mUnknown18=closeButton->mUnknown1C=0;
        closeButton->rotation=0;
    }
}

ObjectiveTooltip::Placement HudTooltip::Bounds() const { return LayoutOf(group); }

void HudTooltip::SetText(const std::string& value) {
    if (label) Caption(label,LOC(host.lua,value.c_str()));
}

void HudTooltip::Fit() {
    auto* panel=scene?scene->Find("ttip_simple"):nullptr;
    if (!panel || !panel->visible || !label || !group) return;
    LabelLines lines;
    auto measure=[&](const char* text) { return host.measure?host.measure(*label,text):0.f; };
    const int width=label->rect.x1-label->rect.x0;
    lines.SetText(label->style.text,nullptr,false,width,label->style.wrap,measure);
    auto r=current.bounds;
    r.x1+=lines.Width(measure)-width;
    group->SetRect(r,true);
    current=Bounds();
}

void HudTooltip::Select(const char* name,const char* text,Placement placement) {
    if (!scene) return;
    active=false;
    group=scene->Find(name);
    if (text) label=scene->Find(text);
    current=placement;
    if (closeGroup) closeGroup->SetVisible(false);
    if (group) group->SetVisible(true);
    for (auto* key:{"ttip_simple","ttip_bg","ttip_large","ttip_build_simple"})
        if (auto* item=scene->Find(key);item && item!=group) item->SetVisible(false);
}

void HudTooltip::UseBackground() { Select("ttip_bg","ttip_label",background); }

void HudTooltip::UseBuild() {
    if (!scene) return;
    for (unsigned i=0;i<costs.size();++i) costs[i]=scene->Find(costNames[i]);
    Select("ttip_build_simple",nullptr,build);
}

void HudTooltip::UseSimple() {
    Select("ttip_simple","ttip_simple_label",simple);
    if (group) group->SetRect(current.bounds,true);
}

void HudTooltip::SetBuild(const ConstructionTip& data,unsigned shortColor) {
    // ConstructionTip has already passed title, role and time through LOC.
    if (data.titleOnly) {
        UseBackground();
        Caption(label,LOC_Fallback(data.title));
        return;
    }
    UseBuild();
    Caption(costs[0],LOC_Fallback(data.title));
    Caption(costs[1],LOC_Fallback(data.role));
    Caption(costs[2],data.mass,data.shortMass?shortColor:0xffffffffu,true);
    Caption(costs[3],data.energy,data.shortEnergy?shortColor:0xffffffffu,true);
    Caption(costs[4],data.time);
}

bool HudTooltip::BuildVisible() const {
    auto* panel=scene?scene->Find("ttip_build_simple"):nullptr;
    return panel && panel->visible;
}
} // namespace Moho::ui
