#include "SkirmishMenu.h"
#include "UISceneChat.h"

namespace Moho {
namespace {
using Action=SkirmishAction;
using Event=GameSessionManager::Event;
struct Binding { const char* key; Action action; };
constexpr Binding controller[]{
    {"SkirmishAnalogHandler",Action::Analog},
    {"SkirmishButtonHandler",Action::Button}
};
constexpr Binding desktop[]{
    {"SkirmishCancelDropdown",Action::CancelDropdown},
    {"SkirmishLaunch",Action::Launch},
    {"SkirmishAIToggle",Action::AIToggle},
    {"SkirmishAISelect",Action::AISelect},
    {"SkirmishTeamToggle",Action::TeamToggle},
    {"SkirmishTeamSelect",Action::TeamSelect},
    {"SkirmishColorToggle",Action::ColorToggle},
    {"SkirmishColorSelect",Action::ColorSelect},
    {"SkirmishFactionToggle",Action::FactionToggle},
    {"SkirmishFactionSelect",Action::FactionSelect},
    {"SkirmishMapSelect",Action::MapSelect},
    {"SkirmishCheckSubmitChat",Action::CheckSubmitChat},
    {"SkirmishBack",Action::Back},
    {"SkirmishShowExclusions",Action::ShowExclusions},
    {"SkirmishGameTypeOptions",Action::GameTypeOptions},
    {"SkirmishShowGameOption",Action::ShowGameOption},
    {"SkirmishGameOptionSelect",Action::GameOptionSelect},
    {"SkirmishSelectFlag",Action::SelectFlag},
    {"SkirmishMuteToggle",Action::MuteToggle},
    {"SkirmishToggleVoice",Action::ToggleVoice},
    {"SkirmishTestPing",Action::TestPing},
    {"SkirmishSetPlayerReady",Action::SetPlayerReady},
    {"SkirmishObserveButton",Action::ObserveButton},
    {"SkirmishSelectAvatar",Action::SelectAvatar}
};
constexpr Binding selectors[]{
    {"GameTypeAnalogHandler",Action::GameTypeAnalog},
    {"GameTypeButtonHandler",Action::GameTypeButton},
    {"MapSelectButtonHandler",Action::MapSelectButton},
    {"MapSelectAnalogHandler",Action::MapSelectAnalog}
};
} // namespace

SkirmishMenu::SkirmishMenu(SkirmishMenuHost& owner)
    : host(owner),listeners(std::make_shared<Listeners>()) {
    listeners->owner=this;
}
SkirmishMenu::~SkirmishMenu() {
    std::lock_guard guard(listeners->lock);
    listeners->owner=nullptr;
}

void SkirmishMenu::Actions(bool add) {
    if (host.actions) return host.actions(add);
    auto apply=[&](const auto& bindings) {
        for (const auto& e:bindings) {
            if (add) {
                if (host.bind) host.bind(e.key,e.action);
            } else if (host.unbind) host.unbind(e.key);
        }
    };
    if (host.controller) {
        apply(controller);
        if (!add) apply(selectors);
    } else apply(desktop);
}

void SkirmishMenu::SessionEvents(bool add) {
    if (host.sessionEvents) return host.sessionEvents(add);
    // The PC close path checks the registration and discards a copy. The
    // session retains callbacks, so they must stop borrowing a destroyed menu.
    GameSessionManager::Listener callback=[weak=std::weak_ptr<Listeners>(listeners)](const Event& e) {
        if (auto state=weak.lock()) {
            std::lock_guard guard(state->lock);
            if (state->owner) state->owner->Signal(e);
        }
        return true;
    };
    auto apply=[&](int id) {
        if (!Current()) return;
        if (add) host.session->AddListener(id,callback);
        else host.session->CheckListener(id,callback);
    };
    apply(Event::PlayerUpdated);
    apply(Event::PlayerAdded);
    apply(Event::MatchStarted);
    apply(Event::PlayerRemoved);
    apply(Event::GameChanged);
    apply(Event::Chat);
    if (!Current()) return;
    if (host.session->Active()) apply(Event::PlayerNotice);
    else {
        apply(Event::Launch);
        apply(Event::State5);
        apply(Event::State6);
    }
}

bool SkirmishMenu::SetSession(GameSessionManager* session) {
    host.session=session;
    refreshMap=refreshSlots=true;
    return true;
}

bool SkirmishMenu::RequestMapRefresh() {
    refreshMap=true;
    return true;
}

void SkirmishMenu::Signal(const Event& event) {
    switch (event.kind) {
    case Event::PlayerUpdated:                                                // 0xc7dc30
    case Event::PlayerAdded:                                                  // 0xc7dc40
        RequestMapRefresh();
        break;
    case Event::PlayerRemoved:                                                // 0xc7dc60
        if (event.player && event.player->mUnknown2A) Disconnected(event.player->mUnknown40);
        RequestMapRefresh();
        break;
    case Event::GameChanged: refreshSlots=true; break;                        // 0xc7dd00
    case Event::PlayerNotice: break;                                          // 0xc7dd10
    case Event::Chat:                                                         // 0xc7dd20
        if (event.player && !event.player->mUnknown40.empty())
            AppendChat(ui::ChatLine(event.player->mUnknown40,event.text));
        else AppendChat({});
        break;
    case Event::MatchStarted:                                                 // 0xc7de20
        Close();
        if (host.transitioning) *host.transitioning=false;
        if (host.controller && host.focus) host.focus(nullptr);
        if (Current()) host.session->AddListener(Event::GameEnded,[fn=host.gameEnded](const Event&) {
            if (fn) fn();
            return true;
        });
        break;
    case Event::Launch: launchPending=true; break;                            // 0xc81560
    case Event::State5: connectionLost=true; break;                            // 0xc81640
    case Event::State6: kicked=true; break;                                    // 0xc815d0
    }
}

void SkirmishMenu::Disconnected(const std::string& player) {
    std::string message=host.localize?host.localize("host_game","player_disconnected"):"player_disconnected";
    AppendChat(ui::ChatDeparture(player,ui::DisconnectSuffix(message)));
}

void SkirmishMenu::SendChat(const char* text) {
    if (!Current()) return;
    if (host.sendChat) host.sendChat(true,text);
    else host.session->SendChat(1,text);
}

void SkirmishMenu::SubmitChat(const std::string& line) {
    if (!Current()) return;
    const auto& local=host.session->LocalPlayer();
    auto text=ui::ChatLine(local.mUnknown40,line);
    SendChat(line.c_str()[0]?line.c_str():nullptr);
    AppendChat(text);
}

void SkirmishMenu::AppendChat(const std::string& line) {
    ui::AppendChatLine(menu,line,host.scrollBottom);
}
} // namespace Moho
