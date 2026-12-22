#include "ObjectivePanel.h"
#include "ObjectiveTiming.h"
#include "Localization.h"
#include "LuaUtility.h"
#include "UISceneButton.h"
#include <algorithm>
#include <climits>

namespace Moho::ui {
namespace {
constexpr const char* commands[]{"SelectObjective","RequestMoveTo","ToggleText","DisplayObjDetail",
                                 "HideObjDetail","GoToResearch","CloseObjRequest",
                                 "ToggleObjectives","ObjectivesAnalogHandler","ObjectivesButtonHandler"};
void Visible(Element* e,bool show) { if (e) e->SetVisible(show); }
Element* Find(Scene* scene,const char* name) { return scene?scene->Find(name):nullptr; }
template<std::size_t N>
void Collect(std::array<Element*,N>& output,Scene* scene,const char* prefix,const char* suffix="") {
    for (std::size_t i=0;i<N;++i)
        output[i]=Find(scene,(prefix+std::to_string(i+1)+suffix).c_str());
}
} // namespace

void ObjectiveTooltip::Load(Scene& tip) {
    scene=&tip;
    if (auto* e=tip.Find("ttip_large")) large={e->rect,e->mUnknown18,e->mUnknown1C,e->rotation};
}

void ObjectiveTooltip::UseLarge() {
    active=true;
    group=Find(scene,"ttip_large");
    label=Find(scene,"ttip_large_label");
    current=large;
    Visible(Find(scene,"g_x_button"),true);
    Visible(group,true);
    Visible(Find(scene,"ttip_simple"),false);
    Visible(Find(scene,"ttip_bg"),false);
    Visible(Find(scene,"ttip_build_simple"),false);
}

void ObjectivePanel::Label(Element* e,const std::string& value) {
    if (!e) return;
    e->style.text=value;
    if (host.setText) host.setText(*e,value);
}

void ObjectivePanel::Texture(Element* e,const char* value) {
    if (!e) return;
    if (host.setTexture) host.setTexture(*e,value);
    else e->style.image.SetTexture(*e,nullptr,value);
}

bool ObjectivePanel::Initialize() {
    if (!host.load) return false;
    if (host.localize) {
        primary=host.localize("objectives_menu","primary");
        secondary=host.localize("objectives_menu","secondary");
    }
    hud.notifications.clear();
    active=hud.added=false;
    if (host.lua)
        layout=LuaImportedField(host.lua,"/lua/ui/game/research/research_layout.lua","research_layout");
    scene=host.load("objectives","hud_objectives");
    if (!scene) return false;
    status=host.load("objective_status","/ui/scenes/objective_status/pc_objective_status.bdf");
    message=Find(status,"label_objcomplete");
    if (hud.controller) InitializeController();
    else {
        popup=scene->Find("g_objective_popup");
        labels=scene->Find("g_labels");
        arrow=scene->Find("b_minmax_arrow");
        close=scene->Find("btn_close");
        Visible(popup,false);
        Visible(labels,false);
        Visible(arrow,false);
        Collect(buttons,scene,"b_obj_icon_");
        Collect(icons,scene,"obj_icon");
        Collect(captions,scene,"label_obj_text");
    }
    selected=-1;
    research=scene->Find("g_obj_researches");
    text=scene->Find("g_obj_text");
    Visible(research,false);
    Visible(text,false);
    Collect(rows,scene,"obj_res_0");
    Collect(checks,scene,"obj_res_0","_check");
    Collect(researchIcons,scene,"obj_res_0","_icon");
    Collect(names,scene,"obj_res_0","_title");
    title=scene->Find("label_objective_name");
    progress=scene->Find("label_objective_status");
    description=scene->Find("label_obj_text");
    if (hud.controller) Detail(false);
    if (host.bind) {
        unsigned first=hud.controller?7:0,last=hud.controller?10:7;
        for (unsigned i=first;i<last;++i) host.bind(commands[i],ObjectiveAction(i));
    }
    if (!hud.controller && host.tooltip) host.tooltip->UseLarge();
    hud.refresh=[this] { Refresh(); };
    hud.completed=[this](Objective& item) { Completed(item); };
    Refresh();
    host.transitions.SetVisible(*scene,false);
    return true;
}

void ObjectivePanel::Activate(bool show) {
    active=show;
    if (hud.controller) return ActivateController(show);
    if (!scene) return;
    host.transitions.SetVisible(*scene,show && !host.hidden);
    if (show && !host.hidden) hud.added=false;
}

void ObjectivePanel::Shutdown() {
    hud.refresh={};
    hud.completed={};
    hud.Clear();
    slots={};
    count=0;
    if (host.remove) {
        host.remove("objectives");
        host.remove("objective_status");
    }
    if (host.unbind) {
        if (hud.controller) {
            for (int i:{7,8,9}) host.unbind(commands[i]);
        } else for (int i:{0,1,2,3,4,6,5}) host.unbind(commands[i]);
    }
    if (hud.controller && host.controller) host.controller->navigation=false;
    savedFocus=nullptr;
    scene=status=nullptr;
    layout={};
}

void ObjectivePanel::Refresh() {
    if (!scene || hud.items.empty()) return;
    if (hud.controller) return RefreshController();
    count=0;
    for (int i=0;i<4;++i) {
        slots[i]=nullptr;
        Visible(buttons[i],false);
        Label(captions[i],{});
    }
    for (auto* icon:icons) Visible(icon,false);
    for (auto& entry:hud.items) {
        if (entry->complete=="complete" || count==4) continue;
        slots[count]=entry.get();
        Visible(buttons[count],true);
        Label(captions[count],LOC(host.lua,entry->title.c_str()));
        if (!entry->actionImage.empty()) Texture(icons[count],entry->actionImage.c_str());
        ++count;
    }
}

void ObjectivePanel::Completed(Objective& objective) {
    for (int i=0;i<4;++i) if (slots[i]==&objective && buttons[i] && buttons[i]->visible) {
        Visible(buttons[i],false);
        HideDetail();
        break;
    }
}

void ObjectivePanel::HideLabels() { Visible(labels,false); }

void ObjectivePanel::HidePopup() {
    for (int i=1;i<=4;++i) Visible(Find(scene,("obj_"+std::to_string(i)+"_at").c_str()),false);
    Visible(popup,false);
}

void ObjectivePanel::HideDetail() {
    if (!hud.controller) {
        HideLabels();
        HidePopup();
    }
}

void ObjectivePanel::ToggleText() {
    expanded=!expanded;
    Visible(labels,expanded);
    auto prefix=std::string("/textures/ui/common/pc/10_7/ingame/arr_")+(expanded?"lf":"rt");
    auto normal=prefix+"_u.dds",over=prefix+"_o.dds";
    if (arrow) SetButtonTextures(*arrow,normal.c_str(),over.c_str(),over.c_str(),normal.c_str(),
                                 host.prepareTexture,host.refreshButton);
}

void ObjectivePanel::Flash(float delta) {
    if (std::none_of(hud.dirty.begin(),hud.dirty.end(),[](bool x){return x;})) {
        flash=0;
        return;
    }
    flash+=delta;
    float value=255.f-flash/ObjectiveTiming::blinkSpeed*255.f;
    int alpha=value>=-0x1p31f && value<0x1p31f?int(value):INT_MIN;
    if (alpha<1) flash=0;
    for (int i=0;i<4;++i) if (icons[i]) {
        auto& color=icons[i]->style.color;
        color=hud.dirty[i]?((color&0xffffffu)|(unsigned(alpha)<<24)):0xffffffffu;
    }
}

void ObjectivePanel::Notify(float delta) {
    if (!hud.notifications.empty() && remaining>0 && gap<=0) {
        remaining-=delta;
        if (remaining<=0) {
            gap=ObjectiveTiming::messageDelay;
            hud.notifications.pop_front();                                   // 0xbf42a0
        }
        if (!hud.notifications.empty() && gap<=0) {
            const auto& item=*hud.notifications.front();
            auto value=LOC(host.lua,"<LOC objectives_0000>Objective Completed");
            if (item.complete!="complete") value=LOC(host.lua,"<LOC objectives_0002>Objective Added");
            if (!item.title.empty()) value+=": "+LOC(host.lua,item.title.c_str());
            Visible(message,true);
            Label(message,value);
        } else Visible(message,false);
    } else {
        Visible(message,false);
        remaining=ObjectiveTiming::messageTime;
        if (gap>0) gap-=delta;
    }
}

void ObjectivePanel::Tick(float delta) {
    if (!scene) return;
    if (!hud.controller) {
        if (!hud.items.empty()) Activate(count>0 && !host.blocked);
        Flash(delta);
    }
    if (selected>=0 && progress && progress->visible) {
        auto* item=slots[selected];
        if (item && progress->style.text!=item->progress) Label(progress,item->progress);
    }
    Notify(delta);
}
} // namespace Moho::ui