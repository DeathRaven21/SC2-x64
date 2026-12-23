#include "SaveLoadMenu.h"
#include "SaveLoadModel.h"

namespace Moho {
namespace {
constexpr const char* commands[]{"ManagerButton1Handler","ManagerButton2Handler",
                                 "ManagerButton3Handler","ManagerListSelect",
                                 "FrontendPopupAnalogHandler","FrontendPopupButtonHandler"};
}

void SaveLoadMenu::Bind(bool enabled) {
    for (unsigned i=host.controller?4u:0u;i<(host.controller?6u:4u);++i) {
        if (enabled) {
            if (host.bind) host.bind(commands[i],SaveLoadAction(i));
        } else if (host.unbind) host.unbind(commands[i]);
    }
}

void SaveLoadMenu::Initialize() {
    if (!host.load) return;
    scene=host.load("save_load_menu",host.controller?"frontend_popup":"frontend_manager");
    if (!scene) return;
    if (host.controller) {
        if (auto* e=scene->Find("label_tooltip")) e->SetVisible(false);
        if (auto* e=scene->Find("x_delete")) e->SetVisible(true);
        ResetSelection();
    }
    host.transitions.SetVisible(*scene,false);
    active=false;
    initialized=true;
}

void SaveLoadMenu::Shutdown() {
    Bind(false);
    if (host.remove) host.remove("save_load_menu");
    first=total=0;
    initialized=false;
    // The alias release ends the host's ownership of the controls.
    previous=selection=nullptr;
    scene=nullptr;
    list={};
}

void SaveLoadMenu::Label(const char* control,const char* key) {
    if (auto* e=scene->Find(control)) {
        std::string text=host.localize?host.localize("save_load_menu",key):key;
        if (host.setText) host.setText(*e,text);
        else e->style.text=std::move(text);
    }
}

void SaveLoadMenu::Refresh() {
    list.element=scene?scene->Find("lb_manager"):nullptr;
    if (host.refreshList) host.refreshList(*this);
}

void SaveLoadMenu::Desktop(bool show) {
    auto* edit=scene->Find("edit_name");
    if (show) pending.clear();
    Bind(show);
    if (show && host.raise) host.raise(scene);
    host.transitions.SetVisible(*scene,show);
    if (show) {
        ui::saveui::Manager model;
        model.mode=mode==0?ui::saveui::Mode::Save:ui::saveui::Mode::Load;
        Label("label_b02",model.secondary);
        Label("label_b03",model.close);
        if (edit) edit->SetVisible(mode==0);
        if (edit && host.editFocus) host.editFocus(*edit,mode==0);
        Label("label_title",model.Title());
        Label("label_b01",model.Primary());
        Refresh();
    } else if (edit && host.editFocus) host.editFocus(*edit,false);
}

void SaveLoadMenu::Controller(bool show) {
    if (host.navigation && (show || !host.transitioning || !*host.transitioning))
        *host.navigation=show;
    if (show) {
        pending.clear();
        previous=host.focused?host.focused():nullptr;
        if (host.focus) host.focus(scene->Find("g_selection_group"));
        if (host.raise) host.raise(scene);
        host.transitions.SetVisible(*scene,true);
        Label("label_y_context","change_device");
        Label("label_title",mode==0?"save_title":"load_title");
        Bind(true);
        Refresh();
    } else if (active) {
        host.transitions.SetVisible(*scene,false);
        if (host.focus) host.focus(previous);
        previous=nullptr;
        Bind(false);
    }
}

void SaveLoadMenu::Activate(bool show) {
    if (!initialized) return;
    if (host.controller) Controller(show);
    else Desktop(show);
    if (active!=show && host.requestPause) host.requestPause(show);
    active=show;
}

void SaveLoadMenu::Open(int value,bool story,bool show) {
    mode=value;
    campaign=story;
    Activate(show);
}

void SaveLoadMenu::ResetSelection() {
    selection=scene?scene->Find("selection01"):nullptr;
    first=0;
}

void SaveLoadMenu::ResetList() {
    ResetSelection();
    Refresh();
}
} // namespace Moho
