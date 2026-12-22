#include "SkirmishMenu.h"
#include "GameSessionManager.h"
#include "LuaTable.h"
#include "UISceneNavigation.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
bool SkirmishMenu::Current() const {
    return host.session && (!host.currentSession || host.currentSession(host.session));
}
bool SkirmishMenu::DLC() const { return host.dlcEnabled && *host.dlcEnabled; }

void SkirmishMenu::Open(int nextMode,int nextExtra) {
    Activate(true,nextMode,nextExtra,FrontendSessionArgs{});
}
void SkirmishMenu::Close() {
    Activate(false,mode,extra,FrontendSessionArgs{});
}

void SkirmishMenu::SaveOptions() {
    if (!host.preference) return;
    auto root=host.preference("profile");
    if (!LuaIsTable(root)) return;
    auto profiles=LuaRawField(root,"profiles");
    const int id=host.preferenceInt?host.preferenceInt("profile.current",0):0;
    if (LuaIsTable(profiles)) {
        auto* lua=profiles.State();
        profiles.Push();
        lua_rawgeti(lua,-1,id);
        LuaObject current(lua,-1);
        lua_pop(lua,2);
        auto values=LuaRawField(current,"options");
        if (LuaIsTable(values)) {
            values.Push();
            auto set=[&](const char* key,const char* text) {
                lua_pushstring(lua,key);
                lua_pushstring(lua,text);
                lua_rawset(lua,-3);
            };
            for (const auto& o:options) {
                // The original indexes without checking the saved selection.
                if (unsigned(o.selected)<o.values.size()) set(o.key.c_str(),o.values[o.selected].key.c_str());
            }
            if (map) set("LastScenario",map->id.c_str());
            lua_pop(lua,1);
        }
    }
    if (host.storePreference) host.storePreference("profile",root);
}

void SkirmishMenu::Visible(const char* key,bool show) {
    if (auto* control=menu->Find(key)) control->SetVisible(show);
}
void SkirmishMenu::VoiceButton() {
    voice=false;
    auto* e=menu->Find("i_voicechat");
    if (!e) return;
    constexpr auto off="/textures/ui/common/pc/frontend/common/mic_off.dds";
    constexpr auto on="/textures/ui/common/pc/frontend/common/mic_on.dds";
    auto& paths=e->style.textures;
    paths[0]=paths[3]=off;
    paths[1]=paths[2]=on;
    if (host.prepare) for (int i=0;i<4;++i) host.prepare(paths[i].c_str());
    if (host.refresh) host.refresh(*e);
}

void SkirmishMenu::MouseControls() {
    Visible("g_gamertag",false);
    Visible("btn_launch",Current() && host.session->Active());
}
void SkirmishMenu::ControllerControls() {
    if (host.focus) if (auto* control=menu->Find("g_control_group")) host.focus(control);
    const bool hosting=Current() && host.session->Active();
    for (auto* key:{"set1_leftarr","set1_rightarr","set2_leftarr","set2_rightarr",
                    "set3_leftarr","set3_rightarr"}) Visible(key,hosting);
    if (hosting) {
        if (host.selectHost) host.selectHost();
    } else if (Current() && host.selectSeat) host.selectSeat(host.session->LocalPlayer().mUnknown28+1);
    if (auto* x=menu->Find("g_context_x"))
        x->SetVisible(Current() && multiplayer && Current() && host.session->Active());
    Visible("g_gametype_arrows",false);
    Visible("g_map_arrows",false);
    if (host.loadPacks && !host.loadPacks(DLC()) && !(host.dialogVisible && host.dialogVisible())) {
        auto ok=host.localize?host.localize(nullptr,"dialog_ok"):"dialog_ok";
        auto msg=host.localize?host.localize("x360_warning","unable_to_load_dlc"):"unable_to_load_dlc";
        if (host.warning) host.warning(msg,ok);
    }
}

void SkirmishMenu::Activate(bool show,int nextMode,int nextExtra,const FrontendSessionArgs&) {
    if (!loaded) LoadOptions();
    if (!show && !active) return;
    active=show;
    if (host.navigation) *host.navigation=show;
    if (host.backdrop) if (auto* rings=host.backdrop->Find("g_rings")) rings->SetVisible(!show);
    if (!show) {
        if (host.dialogVisible && host.dialogVisible() && host.toggleDialog) host.toggleDialog(false);
        if (menu) host.transitions.SetVisible(*menu,false);
        if (host.controller) {
            if (host.focus) host.focus(host.defaultFocus);
        } else if (host.resize) host.resize(false);
        if (host.speaking) host.speaking(false);
        if (Current() && host.sessionEvents) host.sessionEvents(false);
        if (host.actions) host.actions(false);
        if (host.frameUpdates) host.frameUpdates(false);
        SaveOptions();
        if (host.controller && host.selectorVisible && host.selectorVisible() && host.closeSelector)
            host.closeSelector();
        if (host.exclusionsVisible && host.exclusionsVisible() && host.closeExclusions)
            host.closeExclusions();
        return;
    }

    if (host.navigationChanged) *host.navigationChanged=true;
    multiplayer=nextMode!=0;
    mode=nextMode;
    extra=nextExtra;
    if (!menu) return;
    if (!host.controller) {
        if (auto* chat=menu->Find("label_chat_area")) chat->style.text.clear();
        if (host.resize) host.resize(true);
    }
    if (!Current()) return;
    const auto id=host.lastScenario?host.lastScenario():std::string{};
    map=host.catalog?host.catalog->LastScenario(id):nullptr;
    if (Current() && host.sessionEvents) host.sessionEvents(true);
    if (host.actions) host.actions(true);
    if (host.frameUpdates) host.frameUpdates(true);
    if (host.speaking) host.speaking(true);
    if (!host.controller && multiplayer) VoiceButton();
    if (!Current()) return;
    localIndex=host.session->LocalPlayer().mUnknown10;
    if (!Current()) return;
    if (!host.session->Active()) {
        refreshMap=refreshSlots=true;
        if (changed || !host.catalog || host.catalog->Maps().empty()) {
            map=nullptr;
            if (host.loadSetup) host.loadSetup(true,DLC());
        }
        map=host.catalog && !host.catalog->Maps().empty()?&host.catalog->Maps().front():nullptr;
        if (host.displayMap) host.displayMap();
    } else {
        if (host.applyMap) host.applyMap();
        name.clear();
        if (host.displayMap) host.displayMap();
        if (host.fillMapList) host.fillMapList();
    }
    if (host.refreshPlayers) host.refreshPlayers();
    GSMGameData game;
    if (!Current()) return;
    host.session->ReadGame(game);
    if (!extra && host.applyOptions) host.applyOptions(game,true);
    if (host.displayOptions) host.displayOptions(game);
    host.transitions.SetVisible(*menu,true);
    if (!host.controller && host.catalog && !host.catalog->Maps().empty()) {
        Visible("lb_mapsel_dropdown",Current() && host.session->Active());
        Visible("g_gametype",false);
        for (auto* group:{"g_chat","g_observers","g_option8","g_test_ping"})
            ui::SetVisibleByName(menu->Layers(),group,multiplayer);
    }
    if (auto* title=menu->Find("label_title")) {
        title->SetVisible(!multiplayer);
        if (!multiplayer)
            title->style.text=host.localize?host.localize("skirmish_menu","title_skirmish"):"title_skirmish";
    }
    if (!Current()) return;
    host.session->ReadGame(game);
    if (auto* label=menu->Find("mp_game_name")) {
        label->SetVisible(multiplayer);
        if (multiplayer) label->style.text=game.mUnknown84.c_str();
    }
    if (host.controller) ControllerControls();
    else MouseControls();
    if (DLC() && Current() && host.submitPlayer) {
        GSMPlayerData player=host.session->LocalPlayer();
        player.mUnknown3C=true;
        host.submitPlayer(player);
    }
}
} // namespace Moho
