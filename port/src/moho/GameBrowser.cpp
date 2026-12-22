#include "GameBrowser.h"
#include "UISceneRadio.h"
#include <algorithm>
#include <climits>
#include <cmath>

namespace Moho {
namespace {
using Action=GameBrowserAction;
constexpr const char* alias="game_browser";
constexpr struct { const char* name; Action action; } bindings[]{
    {"GameBrowserClickGamerTag",Action::GamerCard},
    {"GameBrowserClickAvatar",Action::GamerCard},
    {"GameBrowserBack",Action::Back},
    {"GameBrowserJoin",Action::Join},
    {"GameBrowserEnterIp",Action::EnterIp},
    {"GameBrowserFilterServers",Action::FilterServers},
    {"GameBrowserRefresh",Action::Refresh},
    {"GameBrowserTabServers",Action::TabServers},
    {"GameBrowserTabFriends",Action::TabFriends},
    {"GameBrowserTabSearch",Action::TabSearch},
    {"GameBrowserSortGameName",Action::SortGameName},
    {"GameBrowserSortMapName",Action::SortMapName},
    {"GameBrowserSortPlayers",Action::SortPlayers},
    {"GameBrowserSortGameType",Action::SortGameType},
    {"GameBrowserSelectRow",Action::SelectRow},
    {"RequestConnectPassword",Action::Connect},
    {"RequestCancelPassword",Action::Cancel},
    {"BrowserPasswordFilter",Action::PasswordFilter},
    {"BrowserRegionFilter",Action::RegionFilter},
    {"PasswordAcquireKeyboardFocus",Action::EditFocus},
    {"PasswordCharHandler",Action::PasswordChar},
    {"SearchCharHandler",Action::SearchChar}
};
int Round(float value) {
    value=std::nearbyint(value);
    return value>=-0x1p31f && value<0x1p31f?int(value):INT_MIN;
}
} // namespace

void GameBrowser::Initialize() {
    if (host.controller) return;
    scene=host.load?host.load(alias,"frontend_mp_browser"):nullptr;
    if (!scene) return;
    host.transitions.SetVisible(*scene,false);
    unsigned index=1;
    for (auto& row:rows) {
        auto prefix="row_"+std::to_string(index++);
        auto find=[&](const char* suffix) { return scene->Find((prefix+suffix).c_str()); };
        row.button=find("");
        row.lock=find("_lock");
        row.gameType=find("_gametype");
        row.map=find("_map");
        row.players=find("_players");
        row.name=find("_name");
        row.ping=find("_ping");
    }
    scrollbar=scene->Find("scrollbar");
    if (scrollbar && host.configureScrollbar) host.configureScrollbar(*scrollbar,*this);
    passwordGroup=scene->Find("g_password");
    passwordEdit=scene->Find("pwd_edit");
    arrows={scene->Find("sort_name_arrow"),scene->Find("sort_map_arrow"),
            scene->Find("sort_players_arrow"),scene->Find("sort_gametype_arrow")};
    playersOnline=scene->Find("label_players_online");
    if (playersOnline) playersOnline->SetVisible(false);
    Label("t_1_2","join_game","connect");
    Label("t_2_2",nullptr,"dialog_cancel");
    if (host.bind) for (auto& entry:bindings) host.bind(entry.name,entry.action);
    status=0;
    reason=0;
    initialized=true;
}

void GameBrowser::Shutdown() {
    if (host.controller) return;
    if (host.unbind) for (auto& entry:bindings) {
        host.unbind(entry.name);
        if (entry.action==Action::Back) host.unbind(entry.name);
    }
    if (host.remove) host.remove(alias);
    initialized=false;
    scene=nullptr;
    scrollbar=passwordGroup=passwordEdit=playersOnline=nullptr;
    arrows.fill(nullptr);
    for (auto& row:rows) {
        row.button=row.lock=row.gameType=row.map=row.players=row.name=row.ping=nullptr;
    }
}

void GameBrowser::Label(const char* control,const char* group,const char* key) {
    auto value=host.localize?host.localize(group,key):key;
    if (auto* label=scene->Find(control)) label->style.text=value.c_str();
}

void GameBrowser::Visible(const char* control,bool show) {
    if (auto* element=scene->Find(control)) element->SetVisible(show);
}

void GameBrowser::Select(ui::Element& element,bool value,bool notify) {
    if (host.radio) host.radio->Select(element,value,notify);
    else ui::SceneRadio{}.Select(element,value,notify);
}

void GameBrowser::UpdateTitle() {
    if (!scene) return;
    std::string title;
    auto text=[this](const char* key) {
        return host.localize?host.localize("game_browser_menu",key):std::string(key);
    };
    if (tab==0) {
        title=text("all_servers");
        Visible("title_friend",false);
        Visible("title_gamename",true);
        Visible("btn_refreshlist",true);
    } else if (tab==1) {
        title=text("friends");
        Visible("btn_refreshlist",true);
        Visible("title_friend",true);
        Visible("title_gamename",false);
    } else if (tab==2) {
        if (auto* searchTab=scene->Find("tab_search");searchTab && !searchTab->checked)
            Select(*searchTab,true,true);
        Visible("btn_refreshlist",false);
        Visible("title_friend",false);
        Visible("title_gamename",true);
        title=text("search_results");
    }
    if (auto* label=scene->Find("label_title")) label->style.text=title.c_str();
}

void GameBrowser::SetScrollbarRange() {
    float total=float(tab==1?friendMaximum:maximum);
    float last=total<13?total:float(int(unsigned(scroll)+13));
    if (scrollbar && host.scrollbarRange) host.scrollbarRange(*scrollbar,{0,total,float(scroll),last});
}

void GameBrowser::SetScroll(int value) {
    // The callbacks clamp against the server count even on the friends tab.
    scroll=std::max(0,std::min(value,int(unsigned(maximum)-13)));
    if (host.refreshRows) host.refreshRows();
}

void GameBrowser::ScrollLines(float delta) { SetScroll(int(unsigned(scroll)+unsigned(Round(delta)))); }
void GameBrowser::ScrollPages(float delta) { ScrollLines(delta*13); }
void GameBrowser::ScrollTo(float line) { SetScroll(Round(line)); }
} // namespace Moho