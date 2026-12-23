#include "ReplayMenu.h"
#include "UISceneEdit.h"

namespace Moho {
namespace {
constexpr const char* commands[]{"ManagerButton1Handler","ManagerButton2Handler",
                                 "ManagerButton3Handler","ManagerListSelect"};
}

void ReplayMenu::Initialize() {
    if (host.controller || !host.load) return;
    scene=host.load("replay_menu","frontend_manager");
    if (!scene) return;
    host.transitions.SetVisible(*scene,false);
    initialized=true;
}

void ReplayMenu::Unbind() {
    if (host.unbind) for (auto* name:commands) host.unbind(name);
}

void ReplayMenu::Shutdown() {
    if (host.controller) return;
    Unbind();
    if (host.remove) host.remove("replay_menu");
    list={};
    initialized=false;
    scene=nullptr;
}

void ReplayMenu::Title(const char* name,const char* group,const char* key) {
    if (auto* e=scene->Find(name)) {
        std::string text=host.localize?host.localize(group,key):key;
        if (host.setText) host.setText(*e,text);
        else e->style.text=std::move(text);
    }
}

void ReplayMenu::Focus(ui::Element* edit,bool value) {
    if (edit && host.editFocus) host.editFocus(*edit,value);
}

void ReplayMenu::Activate(bool show) {
    if (host.controller) return;
    if (!initialized) Initialize();
    if (!scene) return;
    auto* edit=scene->Find("edit_name");
    if (!show) {
        Unbind();
        host.transitions.SetVisible(*scene,false);
        Focus(edit,false);
        if (host.setPaused) host.setPaused(false);
        return;
    }
    pending.clear();
    if (host.bind)
        for (unsigned i=0;i<4;++i) host.bind(commands[i],ReplayAction(i));
    host.transitions.SetVisible(*scene,true);
    Title("label_b02","save_load_menu","button_delete");
    Title("label_b03","save_load_menu","button_close");
    bool save=mode==0;
    if (edit) edit->SetVisible(save);
    Focus(edit,save);
    Title("label_title","replay_menu",save?"replay_save_title":"replay_load_title");
    Title("label_b01","save_load_menu",save?"button_save":"button_load");
    list.element=scene->Find("lb_manager");
    if (host.refreshList) host.refreshList(list);
}

void ReplayMenu::Request(bool save) {
    Open(save?0:1,true);
    if (host.setPaused) host.setPaused(true);
}

bool ReplayMenu::Dispatch(ReplayAction action,const MauiEvent& event) {
    if (action!=ReplayAction::Select && event.keyCode!=1) return true;
    if (!scene) return true;
    auto selected=[&]() -> std::string {
        return unsigned(list.selected)<list.items.size()?list.items[list.selected]:std::string{};
    };
    switch (action) {
    case ReplayAction::Accept:                                                 // 0xc8bd90
        if (mode==0) {
            auto* edit=scene->Find("edit_name");
            if (edit && host.saveReplay) host.saveReplay(edit->style.text);
        } else if (list.selected!=-1 && host.loadReplay) host.loadReplay(selected());
        break;
    case ReplayAction::Delete:                                                 // 0xc8be60
        if (list.selected!=-1 && host.deleteReplay) host.deleteReplay(selected());
        break;
    case ReplayAction::Close:                                                  // 0xc8bf30
        Activate(false);
        break;
    case ReplayAction::Select:                                                 // 0xc8bfb0
        if (list.selected!=-1)
            if (auto* edit=scene->Find("edit_name")) ui::EditBox(*edit).SetText(selected());
        break;
    }
    return true;
}
} // namespace Moho
