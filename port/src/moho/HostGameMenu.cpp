#include "HostGameMenu.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using Action=HostGameAction;
struct Binding { const char* key; Action action; };
constexpr Binding actions[]{
    {"RequestHostGame",Action::Request},
    {"CancelHostGame",Action::Cancel},
    {"EditHost",Action::Edit},
    {"TogglePrivate",Action::TogglePrivate},
    {"HostGameAcquireKeyboardFocus",Action::Focus},
    {"HostGameCharHandler",Action::Character}
};
} // namespace

void HostGameMenu::Text(ui::Element* edit,const std::string& text) {
    if (!edit) return;
    edit->style.text=text;
    if (host.editChanged) host.editChanged(*edit);
}

void HostGameMenu::Check(ui::Element* box,bool state) {
    if (!box) return;
    box->checked=state;
    if (host.controlEvent) {
        MauiEvent change;
        change.type=EMauiEventType(state?21:23);
        change.x=change.y=-1;
        host.controlEvent(*box,change);
    }
    if (host.refreshToggle) host.refreshToggle(*box);
}

void HostGameMenu::Initialize() {
    if (!host.controller) {
        menu=host.load("mp_host","frontend_mp_host");
        if (!menu) return;
        host.transitions.SetVisible(*menu,false);
        buttons=menu->Find("g_btm_buttons");
        submit=menu->Find("b_host");
        cancel=menu->Find("b_cancel");
        title=menu->Find("host_1_edit");
        Text(title,"");
        key=menu->Find("host_2_edit");
        Text(key,"");
        description=menu->Find("host_3_edit");
        Text(description,"");
        lock=menu->Find("host_2_checkbox");
        Check(lock,false);
        lockMark=menu->Find("host_2_check");
        if (lockMark) lockMark->SetVisible(false);
        privacyGroup=menu->Find("g_host_4");
        privacy=menu->Find("host_4_checkbox");
        Check(privacy,false);
        privacyMark=menu->Find("host_4_check");
        if (privacyMark) privacyMark->SetVisible(false);
        if (host.frameUpdates) host.frameUpdates(true);
    }
    initialized=true;
}

void HostGameMenu::Shutdown() {
    if (!host.controller) {
        if (host.frameUpdates) host.frameUpdates(false);
        host.remove("mp_host");
        menu=nullptr;
        active=false;
    }
    initialized=false;
}

void HostGameMenu::FocusTitle() {
    if (!title) return;
    if (host.acquire) host.acquire(*title);
    if (host.selectAll) host.selectAll(*title);
}

void HostGameMenu::Activate(bool show) {
    pending=false;
    if (!initialized) Initialize();
    if (host.controller || !menu || active==show) return;
    active=show;
    if (show) {
        for (auto& entry:actions) host.bind(entry.key,entry.action);
        if (host.catalogReady) {
            Text(title,host.displayName?host.displayName():"");
            FocusTitle();
        }
        host.transitions.SetVisible(*menu,true);
    } else {
        for (auto& entry:actions) host.unbind(entry.key);
        host.transitions.SetVisible(*menu,false);
        if (host.release) {
            if (title) host.release(*title);
            auto* current=host.keyboardFocus?host.keyboardFocus():nullptr;
            if (current) host.release(*current);
        }
    }
}

void HostGameMenu::ValidateTitle() {
    if (!submit || !title) return;
    const auto& name=title->style.text;
    submit->enabled=!name.empty() && !gpg::STR_Trim(name.c_str()).empty();
    if (host.refresh) host.refresh(*submit);
}

void HostGameMenu::ValidateKey() {
    if (!key || !lock || !lockMark) return;
    const bool empty=key->style.text.empty();
    if (empty) Check(lock,false);
    lockMark->SetVisible(!empty && lock->checked);
}

void HostGameMenu::Prompt(bool progress) {
    auto loc=[&](const char* table,const char* id) {
        return host.localize?host.localize(table,id):std::string(id);
    };
    auto label=loc(nullptr,progress?"dialog_cancel":"dialog_ok");
    auto text=progress?loc("host_game","host_in_progress"):
                       loc("multiplayer_general","multiplayer_ConnectionFailed");
    DialogRequest request;
    request.text=text.c_str();
    request.labels[0]=label.c_str();
    if (progress) request.callbacks[0]=host.cancelHost;
    request.pause=true;
    if (host.dialog) host.dialog(request);
}

void HostGameMenu::Update() {
    if (host.controller || !menu) return;
    if (active) {
        ValidateTitle();
        ValidateKey();
    }
    if (!pending || !host.sessionResult) return;
    std::unique_lock<std::recursive_mutex> guard;
    if (host.sessionMutex) guard=std::unique_lock<std::recursive_mutex>(*host.sessionMutex);
    auto& result=*host.sessionResult;
    if (!result) return;
    if (host.closeDialog) host.closeDialog();
    if (result==2) {
        result=0;
        if (host.cancelSession) host.cancelSession();
        Activate(false);
        if (host.mainMenu) host.mainMenu(true);
        Prompt(false);
    } else {
        if (result==3 && host.skirmish) host.skirmish(true,2,0,settings);
        pending=false;
        result=0;
    }
}

void HostGameMenu::RequireKey() {
    Check(lock,true);
    if (lockMark) lockMark->SetVisible(true);
}

void HostGameMenu::TogglePrivate() {
    if (!privacy) return;
    Check(privacy,!privacy->checked);
    if (privacyMark) privacyMark->SetVisible(privacy->checked);
}

void HostGameMenu::Request() {
    if (!title || title->style.text.empty() || !lock || !key ||
        (lock->checked && key->style.text.empty()) || !submit || !submit->enabled) return;
    FrontendSessionArgs args;
    if (description) args.mUnknown38=description->style.text.c_str();
    args.mUnknown54=lock->checked;
    args.mUnknown1C=key->style.text.c_str();
    args.mUnknown00=title->style.text.c_str();
    args.mUnknown55=privacy && privacy->checked;
    settings=args;                                                             // 0xc5bee0
    Activate(false);
    if (!host.catalogReady && host.loadSetup) host.loadSetup(true,true);
    if (!host.openSession || !host.openSession(settings,2)) return;
    if (host.loadSetup) host.loadSetup(true,host.dlcEnabled && *host.dlcEnabled);
    Prompt(true);
    pending=true;
    if (host.startHost) host.startHost();
}

bool HostGameMenu::Dispatch(Action action,ui::Element& source,const MauiEvent& event) {
    switch (action) {
    case Action::Request:                                                      // 0xc5bf70
        if (event.keyCode==1) Request();
        break;
    case Action::Cancel:                                                       // 0xc5bff0
        if (event.keyCode==1) {
            Activate(false);
            if (host.mainMenu) host.mainMenu(true);
        }
        break;
    case Action::Edit:                                                         // 0xc5c070
        if (source.style.text.size()==1 && event.keyCode!=8 && event.keyCode!=127) RequireKey();
        return false;
    case Action::TogglePrivate:                                                // 0xc5c1b0
        if (event.keyCode==1) TogglePrivate();
        break;
    case Action::Focus:                                                        // 0xc5c250
        if (host.acquire) host.acquire(source);
        break;
    case Action::Character:                                                    // 0xc5c2c0
        if (!active) return false;
        if (event.keyCode==13) Request();
        else if (event.keyCode==9 && !(event.modifiers&1) && host.keyboardFocus) {
            auto* current=host.keyboardFocus();
            if (current && current->kind!=ui::Kind::Edit) FocusTitle();
        }
        break;
    }
    return true;
}
} // namespace Moho
