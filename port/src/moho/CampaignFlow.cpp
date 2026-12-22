#include "CampaignMenu.h"
#include "Localization.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
void Rings(ui::Scene* scene,bool show) {
    if (scene) if (auto* group=scene->Find("g_rings")) group->SetVisible(show);
}
} // namespace

bool CampaignMenu::CurrentSession() const {
    return host.session && (!host.currentSession || host.currentSession(host.session));
}

void CampaignMenu::Activate(bool active) {
    if (host.activate) { host.activate(active);return; }
    if (!initialized) Initialize();
    if (!active) {
        if (menu) host.transitions.SetVisible(*menu,false);
        if (host.controller) {
            if (selection) host.transitions.SetVisible(*selection,false);
            if (host.focus) host.focus(host.defaultFocus);
        }
    } else {
        if (host.resetFrontend) host.resetFrontend();
        if (CurrentSession()) {
            if (host.closeSession) host.closeSession(*host.session,true);
            host.session=nullptr;
        }
        UpdateDifficulty();
        if (host.controller) {
            Rings(host.backdrop,true);
            if (menu) host.transitions.SetVisible(*menu,false);
            if (selection) {
                host.transitions.SetVisible(*selection,true);
                if (host.focus)
                    if (auto* wheel=selection->Find("rs_menu_wheel")) host.focus(wheel);
            }
            RefreshFactions();
        } else {
            if (menu) host.transitions.SetVisible(*menu,true);
            SelectFaction("UEF");
            if (menu) Check(menu->Find("campaign_uef"));
            RefreshProgress();
            UpdateDifficulty();
            auto profile=CurrentProfile();
            if (profile.State() && !LuaIsNil(profile)) {
                auto skip=LuaRawField(profile,"NoNis");
                if (!LuaIsNil(skip) && skip.Push()) {
                    skipNIS=lua_toboolean(skip.State(),-1)!=0;
                    lua_pop(skip.State(),1);
                }
                if (menu) if (auto* check=menu->Find("skip_nis_check")) check->SetVisible(skipNIS);
            }
        }
    }
    if (host.navigation) *host.navigation=false;
}

void CampaignMenu::SelectFaction(const std::string& name) {
    if (host.selectFaction) { host.selectFaction(name);return; }
    faction=name;
    if (host.controller) {
        if (name=="Tutorial") Play("select");
        auto* title=menu?menu->Find("label_title"):nullptr;
        auto* image=menu?menu->Find("faction_logo"):nullptr;
        if (title && image) {
            auto data=Field(name.c_str(),true);
            auto text=LuaRawField(data,"title");
            if (text.State() && !LuaIsNil(text)) title->style.text=LOC(host.lua,Text(text).c_str());
            auto logo=LuaRawField(data,"logo");
            if (logo.State() && !LuaIsNil(logo)) {
                image->style.textures[0]=Text(logo);
                if (host.prepare) host.prepare(*image);
            }
        }
        QueueMovie(host.startPreload);
        Rings(host.backdrop,false);
        if (selection) host.transitions.SetVisible(*selection,false);
        if (menu) host.transitions.SetVisible(*menu,true);
        if (host.focus) host.focus(menu?menu->Find("g_campaign"):nullptr);
        if (host.navigation) *host.navigation=true;
        if (host.navigationChanged) *host.navigationChanged=true;
        RefreshProgress();
    }
    index=0;
    SelectOperation(0);
}

bool CampaignMenu::StartTutorial() {
    if (!initialized) Initialize();
    SelectFaction("Tutorial");
    SelectOperation(0);
    RequestLaunch();
    return true;
}
} // namespace Moho