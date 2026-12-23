#include "MultiplayerResultsMenu.h"
#include "FrontendSkirmish.h"
#include "SCGameSessionServices.h"
#include "SessionExit.h"
#include "UISceneConsole.h"
#include "UserFrame.h"

namespace Moho {
std::shared_ptr<SCGameSessionServices> MultiplayerResultsMenu::Prepare(FrontendSkirmish& frontend) {
    auto& services=frontend.sessionHost.services;
    if (!services) services=std::make_shared<SCGameSessionServices>();
    // MatchStarted copies this callback into the launched manager. The
    // title screen may have closed before the simulation reports GameEnded.
    if (!frontend.setupHost.gameEnded) {
        std::weak_ptr<FrontendSummaryState> result=frontend.services.summary;
        frontend.setupHost.gameEnded=[result] {
            if (auto event=result.lock()) {
                event->gameEnded=true;
                event->pending=true;
            }
        };
    }
    return services;
}

MultiplayerResultsMenu::MultiplayerResultsMenu(ui::SceneRuntime& ui,lua_State* state,
                                             SCGameSessionManager& session,SCGameSessionServices& hooks,
                                             std::shared_ptr<FrontendSummaryState> events)
    : MultiplayerResultsMenu(ui,state,static_cast<GameSessionManager&>(session),hooks,std::move(events)) {}

MultiplayerResultsMenu::MultiplayerResultsMenu(ui::SceneRuntime& ui,lua_State* state,
                                             GameSessionManager& session,SCGameSessionServices& hooks,
                                             std::shared_ptr<FrontendSummaryState> events)
    : runtime(ui),manager(session),services(hooks),
      oldScene(hooks.summary),oldVisible(hooks.summaryVisible) {
    host.lua=state;
    host.services=&services;
    host.session=&manager;
    host.events=std::move(events);
    host.navigation=&ui.ticks.navigation;
    host.load=[&ui](const char* alias,const char* name) { return ui.stack.Load(alias,name); };
    host.remove=[&ui](const char* alias) { ui.stack.Remove(alias); };
    host.raise=[&ui](ui::Scene* scene) { if (scene) ui.stack.Raise(scene); };
    host.focused=[&ui] { return ui.ticks.focus; };
    host.focus=[&ui](ui::Element* item) { ui.ticks.SetFocus(item); };
    host.localize=[&ui](const char* group,const char* key) { return ui.scripts.Text(key,group); };
    host.color=[&ui](const char* key) { return ui.scripts.Color(key); };
    host.avatar.device=ui.host.device;
    host.avatar.textures=&ui.textures;
    host.radio.actions=ui.ticks.actions;
    host.radio.dispatch=[&ui](ui::Element& item,const MauiEvent& event) { return ui.ticks.Dispatch(item,event); };
    host.radio.BindTextures(ui.host.device,&ui.textures);
    host.command=[&ui](const char* text) {
        if (ui.builtins.execute) ui.builtins.execute(text);
    };
    if (auto* game=dynamic_cast<SCGameSessionManager*>(&session)) {
        host.submitChat=[game] { game->SubmitSummaryChat(); };
        host.showSummary=[game] { game->ShowSummary(); };
    }
    host.requestExit=[&hooks](int reason,bool now) {
        if (hooks.sessionExit) hooks.sessionExit->Request(reason,now);
    };
    std::weak_ptr<Binding> owner=active;
    host.bind=[this,owner](const char* key,SummaryAction action) {
        auto before=runtime.actions.Size();
        runtime.actions.Bind(key,[this,owner,action](auto& item,const auto& event,const auto&) {
            return !owner.expired() && menu.Dispatch(action,&item,event);
        });
        if (runtime.actions.Size()!=before) bound.emplace(key);
    };
    host.unbind=[this](const char* key) {
        if (bound.erase(key)) runtime.actions.Unbind(key);
    };
    Configure();

    // A copied callback may survive in a delayed completion. It must become
    // inert before any controls or references to this session are released.
    std::function<void()> initialize=[this,owner] { if (!owner.expired()) Initialize(); };
    std::function<void()> populate=[this,owner] {
        if (!owner.expired()) { Configure();menu.Populate(); }
    };
    std::function<void(bool)> toggle=[this,owner](bool show) {
        if (!owner.expired()) { Configure();menu.Activate(show); }
    };
    oldInitialize=std::move(hooks.initializeSummary);
    oldPopulate=std::move(hooks.populateSummary);
    oldToggle=std::move(hooks.toggleSummary);
    hooks.initializeSummary=std::move(initialize);
    hooks.populateSummary=std::move(populate);
    hooks.toggleSummary=std::move(toggle);
}

void MultiplayerResultsMenu::Configure() {
    auto* world=services.world;
    host.hasSession=world!=nullptr;
    host.clock=world?world->Clock():UIClock{};
}
void MultiplayerResultsMenu::Initialize() {
    if (!menu.Current()) menu.Initialize();
}
void MultiplayerResultsMenu::Update() {
    if (!active) return;
    Configure();
    menu.Update();
}
MultiplayerResultsMenu::~MultiplayerResultsMenu() { Shutdown(); }

void MultiplayerResultsMenu::Shutdown() {
    if (!active) return;
    active.reset();
    services.initializeSummary=std::move(oldInitialize);
    services.populateSummary=std::move(oldPopulate);
    services.toggleSummary=std::move(oldToggle);
    if (menu.Visible() && menu.Current()) menu.Activate(false);
    menu.Shutdown();
    services.summary=oldScene;
    services.summaryVisible=oldVisible;
}
} // namespace Moho
