#include "MainMenu.h"
#include "gpg/ByteString.h"

namespace Moho {
namespace {
using Action=MainMenuAction;
struct Binding { const char* name; Action action; };
constexpr Binding callbacks[]{
    {"MainUpdateToolTip",Action::Tooltip},
    {"RequestContinueGame",Action::Continue},
    {"RequestTutorialGame",Action::Tutorial},
    {"RequestCampaignMenu",Action::Campaign},
    {"RequestSkirmishMenu",Action::Skirmish},
    {"MainMenuRequestQuickMatch",Action::QuickMatch},
    {"MainMenuClickAvatar",Action::Avatar},
    {"MainMenuClickChat",Action::Chat},
    {"MainMenuClickLeaderboards",Action::Leaderboards},
    {"MainMenuSelectRanked",Action::Ranked},
    {"ToggleDLCEnabled",Action::ToggleDLC},
    {"RequestPublicGame",Action::PublicGame},
    {"RequestPrivateGame",Action::PrivateGame},
    {"RequestLanGame",Action::LanGame},
    {"RequestLiveMenu",Action::Live},
    {"RequestExtrasMenu",Action::Extras},
    {"RequestOptionsMenu",Action::Options},
    {"RequestExitDialog",Action::Exit},
    {"RequestCredits",Action::Credits},
    {"RequestReplays",Action::Replays},
    {"RequestHostMenu",Action::Host},
    {"RequestLoadCampaign",Action::LoadCampaign},
    {"RequestLoadSkirmish",Action::LoadSkirmish},
    {"ShowMainMenuGroup",Action::ShowGroup},
    {"MainMenuButtonHandler",Action::Button}
};
} // namespace

void MainMenu::Initialize() {
    active=false;
    menu=host.load("main_menu","main_menu");
    if (menu) host.transitions.SetVisible(*menu,true);
    for (const auto& entry:callbacks)
        if (entry.action!=Action::Button || host.controller) host.bind(entry.name,entry.action);

    const auto version=host.localize?host.localize("main_menu","version"):"version";
    if (!menu) return;
    if (auto* label=menu->Find("label_version"))
        label->style.text=gpg::ByteString::Formatted("%s %1.3f\n",version.c_str(),1.26).Text();
    if (host.configureWheel)
        if (auto* wheel=menu->Find("rs_menu_wheel")) host.configureWheel(*wheel,12);
    if (auto* dlc=menu->Find(host.dlcAvailable?"DLC_check":"g_DLC"))
        dlc->SetVisible(host.dlcAvailable && host.dlcEnabled && *host.dlcEnabled);
}

void MainMenu::Shutdown() {
    if (creditsPending && host.creditsFinished) host.creditsFinished({});
    creditsPending=false;
    // The extra legacy action is removed after RequestExitDialog even
    // though this menu did not register it. ToggleDLCEnabled comes last.
    for (int i:{0,1,2,3,4,5,9,6,7,8,11,12,13,14,15,16,17}) host.unbind(callbacks[i].name);
    host.unbind("ForceExitToWindows");
    for (int i:{18,19,20,21,22,23,10}) host.unbind(callbacks[i].name);
    if (host.controller) host.unbind(callbacks[24].name);
    host.remove("main_menu");
    menu=nullptr;
    active=false;
}

void MainMenu::Activate(bool show) {
    if (active==show || !menu) return;
    if (!show && host.acceptRequests) host.acceptRequests(false);
    active=show;
    host.transitions.SetVisible(*menu,show);
    if (show && host.closeSession) host.closeSession();
    if (host.controller) {
        if (show && host.navigation) *host.navigation=false;
        auto* target=show?menu->Find("rs_menu_wheel"):host.defaultFocus;
        if (target && host.focus) host.focus(target);
    }
    if (host.frameUpdates) host.frameUpdates(show);
    if (show) {
        if (host.refreshUser) host.refreshUser();
        else RefreshUser();
        if (host.userUpdates) host.userUpdates(true);
    }
    if (host.joinRequests) host.joinRequests(show);
    if (host.joinResults) host.joinResults(show);
    if (show) {
        if (host.acceptRequests) host.acceptRequests(true);
        if (host.selectUser) host.selectUser(host.displayName?host.displayName():"Default");
    } else if (host.userUpdates) host.userUpdates(false);
}
} // namespace Moho
