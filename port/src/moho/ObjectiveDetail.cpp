#include "ObjectivePanel.h"
#include "Localization.h"
#include "LuaTable.h"
#include "MauiEvent.h"
#include "UISceneRadio.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
void Visible(Element* e,bool show) { if (e) e->SetVisible(show); }

std::string Group(const std::string& tech) {                                   // 0xbf2860
    if (tech.size()<2) return {};
    std::string faction;
    switch (tech[0]) {
    case 'C': faction="CYBRAN_";break;
    case 'I': faction="ILLUMINATE_";break;
    case 'U': faction="UEF_";break;
    default: return {};
    }
    switch (tech[1]) {
    case 'A': return faction+"AIR";
    case 'B': return faction+"STRUCTURES";
    case 'C': return faction+"COMMANDER";
    case 'L': return faction+"LAND";
    case 'S': return faction+"NAVAL";
    default: return {};
    }
}

std::string Value(const LuaObject& object) {
    if (!object.Push()) return {};
    auto* state=object.State();
    auto* text=LuaArgument(state,-1).ToString();
    std::string result=text?text:"";
    lua_pop(state,1);
    return result;
}
} // namespace

Element* ObjectiveResearch::Find(unsigned key) const {
    // +0x54 == 7 is the runtime button type passed at 0xb0f8d4.
    // The packaged widget table index for Kind::Button is one lower.
    for (auto* e:controls)
        if (e && unsigned(e->userData)==key && e->kind==Kind::Button) return e;
    return nullptr;
}

void ObjectiveResearch::Select(const std::string& name) {
    if (name.empty() || !hasArmy || !hasArmy()) return;
    auto section=Group(name);
    // STRUCTURE is singular here even though the layout name ends in STRUCTURES.
    for (auto* suffix:{"LAND","AIR","NAVAL","STRUCTURE","COMMANDER"})
        if (gpg::STR_EndsWithNoCase(section.c_str(),suffix) && selectCategory) selectCategory(suffix);
    group=section;
    if (rebuild) rebuild(true);
    if (id) {
        auto* button=Find(id(name));
        if (button && focus) focus(*button);
    }
}

std::string ObjectivePanel::ResearchIcon(const std::string& tech) const {
    auto group=Group(tech);
    if (group.empty() || !LuaIsTable(layout)) return {};
    auto section=LuaRawField(layout,group.c_str());
    if (!LuaIsTable(section)) return {};
    auto node=LuaRawField(section,tech.c_str());
    return LuaIsTable(node)?Value(LuaRawField(node,"icon")):std::string{};
}

void ObjectivePanel::Enable(Element* button,bool enabled) {
    if (!button) return;
    button->enabled=enabled;
    if (hud.controller && host.controller && host.controller->radio)
        host.controller->radio->Refresh(*button);
    else if (host.refreshButton) host.refreshButton(*button);
}

void ObjectivePanel::Detail(bool show) {
    if (hud.controller) {
        Visible(summary,!show);
        Visible(details,show);
    }
    for (auto* e:rows) Visible(e,false);
    Visible(research,false);
    Visible(text,false);
    for (auto* e:checks) Visible(e,false);
    if (!show) return;
    if (!hud.controller) Visible(close,true);
    for (auto* e:{title,progress,description}) Label(e,{});
    if (hud.controller) Visible(heading,false);
    for (auto* e:{title,progress,description,research,text}) Visible(e,false);
    if (hud.controller) for (auto* button:buttons) Visible(button,true);
    for (auto* e:buttons) Enable(e,false);
    if (hud.controller) {
        for (auto* e:icons) Visible(e,false);
        for (auto* e:classes) Visible(e,false);
    }
    for (int i=0;i<4;++i) {
        auto* item=slots[i];
        if (!item || item->complete=="complete") continue;
        Enable(buttons[i],true);
        item->extra=item->type=="primary"?primary:secondary;
        if (hud.controller)
            Texture(classes[i],item->type=="primary"?
                    "/textures/ui/common/360/sd/ingame/objectives/primary.dds":
                    "/textures/ui/common/360/sd/ingame/objectives/secondary.dds");
        if (!item->actionImage.empty()) {
            Visible(icons[i],true);
            Texture(icons[i],item->actionImage.c_str());
        }
        if (hud.controller) Visible(classes[i],true);
    }
    if (hud.controller && (selected<0 || selected>=4 || !buttons[selected] || !buttons[selected]->visible))
        Cycle(true);
    if (selected<0 || selected>=4 || !buttons[selected] || !buttons[selected]->visible) return;
    auto* item=slots[selected];
    if (!item) return;
    Label(title,item->extra+" - "+LOC(host.lua,item->title.c_str()));
    Visible(title,true);
    Label(progress,item->progress);
    Visible(progress,true);
    if (hud.controller) Visible(heading,true);
    bool isResearch=!item->targets.empty() && item->targets.begin()->second.type=="Research";
    Visible(research,isResearch);
    Visible(text,!isResearch);
    if (!isResearch) {
        Label(description,LOC(host.lua,item->description.c_str()));
        Visible(description,true);
        return;
    }
    researchCount=0;
    for (int i=0;i<3;++i) {
        auto it=item->targets.find(i);
        Visible(rows[i],it!=item->targets.end());
        if (it==item->targets.end()) continue;
        auto& target=it->second;
        Label(names[i],LOC(host.lua,target.name.c_str()));
        auto path=ResearchIcon(Value(target.value));
        if (!path.empty()) Texture(researchIcons[i],path.c_str());
        Visible(checks[i],!target.active);
        Enable(rows[i],target.active);
        ++researchCount;
    }
    if (hud.controller) Focus(research);
}

void ObjectivePanel::ShowDetail(Element* source,bool clicked) {
    if (!scene || !source || !source->visible) return;
    if (host.researchActive && clicked) {
        if (host.closeResearch) host.closeResearch();
        host.researchActive=false;
    }
    Visible(popup,clicked);
    Visible(labels,true);
    for (auto* caption:captions) Visible(caption,false);
    if (host.tooltipBlocked) return;
    std::array<Element*,4> pointers{};
    for (int i=0;i<4;++i) {
        pointers[i]=scene->Find(("obj_"+std::to_string(i+1)+"_at").c_str());
        Visible(pointers[i],false);
    }
    int slot=-1;
    for (int i=0;i<4;++i) if (buttons[i]==source) {
        selected=slot=i;
        if (!clicked) {
            Visible(captions[i],true);
            return;
        }
        hud.dirty[i]=false;
        if (icons[i]) icons[i]->style.color=0xffffffffu;
        Visible(captions[i],false);
        if (!i) Visible(pointers[i],true);
        Detail(true);
        if (i) Visible(pointers[i],true);
        break;
    }
    if (!clicked) return;
    auto* item=slot>=0?slots[slot]:nullptr;
    Enable(scene->Find("btn_zoomto"),item && !item->targets.empty() &&
           item->targets.begin()->second.type!="Invalid");
}

void ObjectivePanel::ResearchTarget(int index) {
    selectedResearch=index+1;
    if (hud.controller) Activate(!active);
    else {
        Visible(popup,false);
        HidePopup();
    }
    if (host.openResearch) host.openResearch();
    if (selected<0 || selected>=4 || !slots[selected]) return;
    auto& item=*slots[selected];
    if (item.targets.empty() || item.targets.begin()->second.type!="Research") return;
    auto name=Value(item.Target(index).value);
    if (host.research) host.research->Select(name);
}

bool ObjectivePanel::Dispatch(ObjectiveAction action,const MauiEvent& event,Element* source) {
    switch (action) {
    case ObjectiveAction::Select:                                               // 0xbf33c0
        if (event.keyCode==3) {
            for (int i=0;i<4;++i) if (buttons[i]==source) MoveTo(slots[i]);
        } else if (popup && popup->visible) HidePopup();
        else ShowDetail(source,true);
        break;
    case ObjectiveAction::MoveTo: return RequestMoveTo(source,event.keyCode);
    case ObjectiveAction::ToggleText:                                           // 0xbf3520
        if (event.keyCode==1) ToggleText();
        break;
    case ObjectiveAction::DisplayDetail:                                        // 0xbf3590
        if (!popup || !popup->visible) ShowDetail(source,false);
        break;
    case ObjectiveAction::HideDetail: HideLabels();break;                        // 0xbf3610
    case ObjectiveAction::Research:                                             // 0xbf3690
        if (event.keyCode==1)
            for (int i=0;i<3;++i) if (rows[i]==source) ResearchTarget(i);
        break;
    case ObjectiveAction::Close:                                                // 0xbf3770
        if (event.keyCode==1) HidePopup();
        break;
    case ObjectiveAction::Toggle:
    case ObjectiveAction::Analog:
    case ObjectiveAction::Button:
        if (!hud.controller) return false;
        HandleController(action,event,source);
        break;
    default: return false;
    }
    return true;
}
} // namespace Moho::ui