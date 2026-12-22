#include "GameBrowser.h"
#include "MauiEvent.h"

namespace Moho {
void GameBrowser::Reload() {
    scroll=0;
    ClearLists();
    RequestLists(false);
    InvalidateRows();
}

void GameBrowser::SearchTab(bool copyText) {
    scroll=0;
    tab=2;
    UpdateTitle();
    ClearLists();
    if (copyText && scene)
        if (auto* edit=scene->Find("search_edit")) search=edit->style.text;
    FindByName();
    InvalidateRows();
}

bool GameBrowser::Dispatch(GameBrowserAction action,const MauiEvent& event,
                           ui::Element* source,const std::string& argument) {
    using Action=GameBrowserAction;
    const int key=event.keyCode;
    auto focus=[this](ui::Element* edit) {
        if (edit && (!host.editFocus || host.editFocus()!=edit)) Acquire(*edit);
    };
    switch (action) {
    case Action::GamerCard:
        if (host.gamerCard) host.gamerCard();
        break;
    case Action::Back:
        if (key==1) {
            Activate(false);
            if (host.mainMenu) host.mainMenu(true);
        }
        break;
    case Action::Join:
        if (key==1) Join();
        break;
    case Action::EnterIp:
    case Action::FilterServers:
        break;
    case Action::Refresh:
        if (key==1) Reload();
        break;
    case Action::TabServers:
    case Action::TabFriends: {
        int next=action==Action::TabFriends?1:0;
        if (tab!=next) {
            scroll=0;
            tab=next;
            UpdateTitle();
            ClearLists();
            RequestLists(false);
            InvalidateRows();
        }
        break;
    }
    case Action::TabSearch:
        SearchTab(!argument.empty());
        break;
    case Action::SortGameName:
    case Action::SortMapName:
    case Action::SortPlayers:
    case Action::SortGameType: {
        int index=int(action)-int(Action::SortGameName);
        ascending[index]=!ascending[index];
        SetSort(index);
        InvalidateRows();
        break;
    }
    case Action::SelectRow:
        if (source && unsigned(source->selectionIndex)<rows.size())
            selected=rows[source->selectionIndex].index;
        break;
    case Action::Connect:
        if (key==1) ConfirmPassword();
        break;
    case Action::Cancel:
        if (key==1) HidePassword();
        break;
    case Action::PasswordFilter:
        unknown274=!unknown274;
        if (source) Check(*source,unknown274);
        if (scene) Visible("password_check",unknown274);
        if (key==1) Reload();
        break;
    case Action::RegionFilter:
        filter=filter?0:2;
        if (source) Check(*source,filter!=0);
        if (scene) Visible("region_check",filter!=0);
        if (key==1) Reload();
        break;
    case Action::EditFocus:
        if (source) Acquire(*source);
        break;
    case Action::PasswordChar:
        if (!passwordGroup || !passwordGroup->visible) return false;
        if (key==9) focus(passwordEdit);
        else if (key==13) ConfirmPassword();
        else if (key==27) HidePassword();
        break;
    case Action::SearchChar:
        if (passwordGroup && passwordGroup->visible) return false;
        if (key==9) focus(source);
        else if (key==13) SearchTab(true);
        break;
    }
    return true;
}
} // namespace Moho