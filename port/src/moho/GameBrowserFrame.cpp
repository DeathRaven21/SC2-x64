#include "GameBrowser.h"
#include "FrontendMods.h"
#include "FrontendPlayer.h"
#include "UIDialog.h"
#include "UISceneCheckbox.h"

namespace Moho {
void GameBrowser::ClearLists() {
    std::lock_guard lock(mutex);
    for (auto& list:games) list.clear();
}

void GameBrowser::RequestLists(bool named) {
    if (!host.beginFind) return;
    auto request=[&](int kind) {
        host.beginFind(*this,kind,FilterType(),unknown274,host.dlcEnabled && *host.dlcEnabled);
    };
    request(named?2:0);
    request(1);
}

void GameBrowser::FindByName() {
    if (host.clearQuery) host.clearQuery();
    if (host.addQuery) host.addQuery(search.c_str());
    RequestLists(true);
}

void GameBrowser::Check(ui::Element& item,bool value) {
    if (host.checkbox) host.checkbox->Select(item,value);
    else ui::SceneCheckbox{}.Select(item,value);
}

void GameBrowser::Activate(bool show) {
    if (host.controller) return;
    if (!initialized) Initialize();
    if (!scene) return;
    if (show) {
        tab=0;
        if (auto* servers=scene->Find("tab_server")) Select(*servers,true,true);
        UpdateTitle();
        bool region=filter!=0;
        if (auto* box=scene->Find("region_checkbox")) Check(*box,region);
        Visible("region_check",region);
        if (auto* box=scene->Find("password_checkbox")) Check(*box,unknown274);
        Visible("password_check",unknown274);
        maps.clear();
        auto dlc=[&] { return host.dlcEnabled && *host.dlcEnabled; };
        if (dlc()) {
            if (host.activateMods) host.activateMods();
            else if (host.state) LoadOfficialSessionMods(host.state);
        }
        if (host.loadSetup) host.loadSetup(false,dlc());
        if (host.catalog)
            for (auto& map:*host.catalog) maps[map.id]=map.name;
        selected=-1;
        {
            std::lock_guard lock(mutex);
            status=0;
            reason=0;
        }
        ClearLists();
        InvalidateRows();
        if (mode==2 && host.player && host.player->platform) {
            if (auto* tag=scene->Find("label_gamertag"))
                Truncated(*tag,host.player->PlatformName().Text());
            if (host.clearQuery) host.clearQuery();
            RequestLists(false);
            auto id=host.player->userID();
            if (host.hasAvatar && host.hasAvatar(id) && host.applyAvatar)
                if (auto* avatar=scene->Find("avatar")) host.applyAvatar(*avatar);
        }
        if (host.frameUpdates) host.frameUpdates(true);
    } else {
        ClearSelection();
        if (mode==1 && host.stopLan) host.stopLan();
        else if (mode==2 && host.player && host.player->platform && host.stopFind) host.stopFind();
        if (host.frameUpdates) host.frameUpdates(false);
        if (host.releaseInput) host.releaseInput();
    }
    host.transitions.SetVisible(*scene,show);
}

void GameBrowser::Joined() {
    if (host.closeDialog) host.closeDialog();
    Activate(false);
    if (host.skirmish) host.skirmish(1,true);
}

void GameBrowser::Update() {
    // A notification for the other tab is left pending until it becomes
    // current. A refresh can dispatch an action that changes tabs.
    for (bool friends:{false,true}) {
        bool repaint=false;
        {
            std::lock_guard lock(mutex);
            if (changed[friends] && (tab==1)==friends) {
                changed[friends]=false;
                repaint=true;
            }
        }
        if (repaint) InvalidateRows();
    }
    int result;
    unsigned error;
    {
        std::lock_guard lock(mutex);
        result=status;
        error=reason;
    }
    if (result==2) {
        if (host.closeDialog) host.closeDialog();
        Joined();
    } else if (result==3) {
        ResetSession();
        auto text=[this](const char* table,const char* key) {
            return host.localize?host.localize(table,key):std::string(key);
        };
        auto message=error==0x2000?text("join_game","join_mod_mismatch"):
                     error==0x4000?text("skirmish_menu","dlc_client_nojoin_pc"):
                                   text("join_game","join_general_fail");
        auto cancel=text(nullptr,"dialog_cancel");
        DialogRequest request;
        request.text=message.c_str();
        request.labels[0]=cancel.c_str();
        request.pause=true;
        if (host.dialog) host.dialog(request);
        ClearLists();
        RequestLists(false);
        InvalidateRows();
    }
    std::lock_guard lock(mutex);
    status=0;
    reason=0;
}
} // namespace Moho