#include "ObjectivePanel.h"
#include "UISceneRadio.h"
#include "MauiEvent.h"

namespace Moho::ui {
namespace {
void Visible(Element* e,bool value) { if (e) e->SetVisible(value); }
}

void ObjectivePanel::InitializeController() {
    expanded=false;
    summary=scene->Find("g_obj");
    details=scene->Find("g_newobjs");
    heading=scene->Find("label_title");
    for (int i=0;i<4;++i) {
        auto n=std::to_string(i+1);
        buttons[i]=scene->Find(("rb_obj_"+n).c_str());
        icons[i]=scene->Find(("obj"+n+"_icon").c_str());
        classes[i]=scene->Find(("obj"+n+"_class").c_str());
    }
}

void ObjectivePanel::Focus(Element* e) {
    auto* c=host.controller;
    if (!c) return;
    c->current=e;
    if (c->focus) c->focus(e);
}

void ObjectivePanel::Check(Element* item,bool checked) {
    if (!item) return;
    auto* c=host.controller;
    if (c && c->select) c->select(*item,checked);
    else if (c && c->radio) c->radio->Select(*item,checked);
    else item->checked=checked;
}

void ObjectivePanel::ActivateController(bool show) {
    auto* c=host.controller;
    if (c && show) c->navigation=true;
    if (!scene) return;
    if (show && !host.hidden) {
        host.transitions.SetVisible(*scene,true);
        hud.added=false;
        if (c) {
            savedFocus=c->current;
            Focus(text);
            if (c->gestures) c->gestures(false);
            restoreSecondary|=c->secondaryActive;
            c->secondaryAllowed=false;
            if (restoreSecondary && c->secondary) {
                c->secondaryActive=false;
                host.transitions.SetVisible(*c->secondary,false);
            }
        }
        if (selectedResearch>=1 && selectedResearch<=3) Check(rows[selectedResearch-1],true);
    } else {
        if (c) {
            if (savedFocus) Focus(savedFocus);
            savedFocus=nullptr;
            if (c->gestures) c->gestures(true);
            c->secondaryAllowed=true;
            if (restoreSecondary) {
                if (c->secondary) {
                    c->secondaryActive=!host.blocked;
                    host.transitions.SetVisible(*c->secondary,!host.blocked && !host.hidden);
                }
                restoreSecondary=false;
            }
        }
        host.transitions.SetVisible(*scene,false);
    }
    Detail(show);
}

void ObjectivePanel::RefreshController() {
    for (auto* e:{title,progress,description}) Label(e,{});
    for (auto* e:{heading,title,progress,description,research,text}) Visible(e,false);
    count=0;
    for (int i=0;i<4;++i) {
        slots[i]=nullptr;
        Visible(buttons[i],true);
        Enable(buttons[i],false);
    }
    for (auto* e:icons) Visible(e,false);
    for (auto& item:hud.items)
        if (item->complete!="complete" && count<4) slots[count++]=item.get();
    if (count && (selected<0 || selected>=count)) {
        selected=0;
        Check(buttons[0],true);
    }
    Detail(active);
}

void ObjectivePanel::Cycle(bool forward) {
    if (!count) return;
    if (selected>=0 && selected<4) Check(buttons[selected],false);
    selected+=forward?1:-1;
    if (selected>=count) selected=0;
    else if (selected<0) selected=count-1;
    Check(buttons[selected],true);
    Detail(active);
}

void ObjectivePanel::StepResearch(bool forward) {
    if (selectedResearch>=1 && selectedResearch<=3) Check(rows[selectedResearch-1],false);
    selectedResearch+=forward?1:-1;
    if (forward && selectedResearch>researchCount) selectedResearch=1;
    if (!forward && selectedResearch<1) selectedResearch=researchCount;
    if (selectedResearch>=1 && selectedResearch<=3) Check(rows[selectedResearch-1],true);
}

void ObjectivePanel::HandleController(ObjectiveAction action,const MauiEvent& event,Element* source) {
    if (action==ObjectiveAction::Toggle) {                                      // 0xbf37e0
        Activate(!active);
        return;
    }
    if (!source || !active || !details || !details->visible) return;
    bool list=research && research->visible;
    if (action==ObjectiveAction::Analog) {                                      // 0xbf39a0
        if (list && event.type==MET_JoystickAnalogMotion && event.axis==EMJA_LeftThumbstick) {
            if (event.joystickY>7849) StepResearch(false);
            if (event.joystickY<-7849) StepResearch(true);
        }
        return;
    }
    if (event.type!=MET_JoystickButtonRelease) return;                          // 0xbf3a70
    auto* c=host.controller;
    switch (event.button) {
    case EMJB_DPadUp: if (list) StepResearch(false);break;
    case EMJB_DPadDown: if (list) StepResearch(true);break;
    case EMJB_Y:
        if (list) ResearchTarget(selectedResearch-1);
        else MoveToSelected();
        break;
    case EMJB_B: case EMJB_Back: if (!c || !c->locked) Activate(false);break;
    case EMJB_LeftShoulder: case EMJB_RightShoulder: Cycle(event.button==EMJB_RightShoulder);break;
    case EMJB_Start: if (c && c->pause) c->pause();break;
    default: break;
    }
}
} // namespace Moho::ui