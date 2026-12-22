#include "FrontendLifecycle.h"
#include "GameSessionManager.h"
#include "LoadingScreen.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "MauiCursor.h"
#include "SessionExit.h"
#include "SoundManager.h"
#include "UIFrontEnd.h"
#include "UISceneConsole.h"
#include "UISceneMovie.h"
#include "UserOptions.h"
#include "UserPrefs.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Text(const LuaObject& field) {
    if (!field.Push()) return {};
    auto* state=field.State();
    auto* value=lua_tostring(state,-1);
    std::string result=value?value:"";
    lua_pop(state,1);
    return result;
}
} // namespace

thread_local FrontendLifecycle* FrontendLifecycle::current=nullptr;

FrontendLifecycle::~FrontendLifecycle() {
    if (current==this) Shutdown();
}

void FrontendLifecycle::Warn(const char* key) {
    auto lookup=[this](const char* group,const char* name) {
        return host.localize?host.localize(group,name):host.runtime.scripts.Text(name,group);
    };
    auto ok=lookup(nullptr,"dialog_ok");
    auto message=lookup("x360_warning",key);
    DialogRequest warning;
    warning.text=message.c_str();
    warning.labels[0]=ok.c_str();
    warning.pause=true;
    if (host.showDialog) host.showDialog(warning);
}

void FrontendLifecycle::Reverb(const char* name) {
    if (host.reverb) host.reverb(name);
    else SoundManager::Get().SetAmbientReverb(name);
}

void FrontendLifecycle::LoadSettings() {
    auto settings=LuaImportedField(host.state,"/lua/ui/frontendsettings.lua","frontend_settings");
    if (LuaIsNil(settings)) return;
    Reverb("Main_Menu");
    auto music=Text(LuaRawField(LuaRawField(settings,"music"),"main_menu"));
    if (host.play) host.play(music.c_str(),front.sound);
    else if (SoundManager::Get().GetEvent(music.c_str(),front.sound)) front.sound.Start();
    auto* control=front.background?front.background->Find("movie"):nullptr;
    if (!control || LuaIsNil(LuaRawField(settings,"bg_movie"))) return;
    auto path=Text(LuaRawField(settings,"bg_movie"));
    auto& getMovie=front.movie?front.movie:host.runtime.movie;
    if (getMovie) if (auto* playback=getMovie(*control)) {
        playback->Open(path.c_str(),false,false);
        if (playback->player) playback->Play();
    }
}

void FrontendLifecycle::Initialize() {
    if (host.loading && host.loading->Visible()) {
        host.loading->Activate(false);
        host.loading->Shutdown();
    }
    auto enabled=host.preferences.Option("DLCEnabled");
    if (!LuaIsNil(enabled) && host.dlcAvailable && enabled.Push()) {
        front.dlcEnabled=lua_toboolean(enabled.State(),-1)!=0;
        lua_pop(enabled.State(),1);
    }
    auto& ui=host.runtime;
    if (host.deviceLoad) host.deviceLoad(true);
    ui.ticks.SetFocus(&front.layer);
    host.defaultFocus=&front.layer;
    if (ui.host.display) ui.host.display->RegisterUpdate(UIFrontEnd::Update);
    ui.textures.collecting=true;
    front.background=ui.stack.Load("frontend_movie","frontend_movie");
    if (host.controller) front.rings=ui.stack.Load("frontend_rings","frontend_rings");
    host.main.Initialize();
    host.live.Initialize();
    host.browser.Initialize();
    host.options.Initialize();
    host.movies.Initialize();
    host.hostGame.Initialize();
    host.saves.Initialize();
    host.replays.Initialize();
    host.ranked.Initialize();
    host.skirmish.Initialize();
    front.sessions->Set({});
    current=this;
    host.exit.Subscribe(Exit);
    host.exit.SubscribeGame(UIFrontEnd::GameChanged);
    host.dialog.Initialize();
    ui.textures.Finalize(ui.host.device,host.refresh);
    host.main.Activate(true);
    if (front.profileChanged) {
        Warn("profile_changed");
        front.profileChanged=false;
    }
    if (front.networkLost) {
        Warn("network_lost");
        front.networkLost=false;
    }
    if (auto* cursor=host.cursor?host.cursor():nullptr) cursor->SetJoystickVisible(false);
    if (host.deviceLoad) host.deviceLoad(false);
    LoadSettings();
    EnsureUserProfile(host.state,"Default");
    if (host.loadOptions) host.loadOptions();
    if (host.markChanged) host.markChanged("fidelity_presets");
    if (host.saveOptions) host.saveOptions(false,false);
    host.currentColor=host.targetColor=0xff0000ffu;
    if (host.lightsEnabled) {
        if (host.color) host.color(0x7ffffff,host.currentColor);
        if (host.commit) host.commit();
    }
    if (host.moveLegacy) host.moveLegacy();
    if (host.refreshMaps) host.refreshMaps();
    if (host.skirmishChanged) *host.skirmishChanged=true;
}

void FrontendLifecycle::Exit(int reason) {
    if (current) current->OnExit(reason);
}

void FrontendLifecycle::OnExit(int reason) {
    if (!front.Active() || MainActive()) return;
    if (auto* session=front.sessions->Current()) session->RequestTrim();
    if (host.closeSkirmish) host.closeSkirmish();
    host.options.Activate(false);
    host.matchmaking.Activate(false);
    host.browser.Activate(false);
    host.hostGame.Activate(false);
    host.movies.Activate(false);
    host.main.Activate(false);
    Shutdown();
    front.SetActive(false);
    Initialize();
    front.SetActive(true);
    if (reason==3) Warn("network_lost");
    if (reason==4) Warn("profile_changed");
}

void FrontendLifecycle::Remove(const FrontendPanel& panel,const char* alias,
                               const char* analog,const char* button) {
    if (panel.shutdown) {
        panel.Shutdown();
        return;
    }
    if (analog) host.runtime.actions.Unbind(analog);
    if (button) host.runtime.actions.Unbind(button);
    host.runtime.stack.Remove(alias);
}

void FrontendLifecycle::Shutdown() {
    host.exit.Unsubscribe(Exit);
    host.exit.UnsubscribeGame(UIFrontEnd::GameChanged);
    if (current==this) current=nullptr;
    auto& ui=host.runtime;
    if (front.background) {
        auto& getMovie=front.movie?front.movie:ui.movie;
        if (auto* control=front.background->Find("movie");control && getMovie)
            if (auto* playback=getMovie(*control)) playback->Stop();
        ui.stack.Remove("frontend_movie");
        front.background=nullptr;
    }
    ui.stack.Remove("frontend_rings");
    front.rings=nullptr;
    ui.ticks.SetFocus(nullptr);
    host.main.Shutdown();
    host.skirmish.Shutdown();
    if (host.controller)
        Remove(host.playerOptions,"skirmish_player_options","FrontendPopupAnalogHandler","FrontendPopupButtonHandler");
    Remove(host.exclusions,"skirmish_exclusions","FrontendPopupAnalogHandler","FrontendPopupButtonHandler");
    Remove(host.customAI,"custom_ai");
    host.campaign.Shutdown();
    host.browser.Shutdown();
    host.live.Shutdown();
    if (host.controller)
        Remove(host.leaderboards,"leaderboards","LeaderboardJoystickAnalogHandler","LeaderboardJoystickButtonHandler");
    if (host.leaderboardInitialized) *host.leaderboardInitialized=false;
    host.dialog.Shutdown();
    host.options.Shutdown();
    host.defaultFocus=nullptr;
    if (ui.host.display) ui.host.display->UnregisterUpdate(UIFrontEnd::Update);
    host.hostGame.Shutdown();
    host.saves.Shutdown();
    host.replays.Shutdown();
    if (host.controller)
        Remove(host.searchOptions,"custom_game_options","SearchOptionsAnalogHandler","SearchOptionsButtonHandler");
    host.movies.Shutdown();
    ui.textures.Release();
    if (auto* cursor=host.cursor?host.cursor():nullptr) cursor->SetJoystickVisible(true);
    Reverb("Generic");
    front.sound.Stop(true);
}
} // namespace Moho
