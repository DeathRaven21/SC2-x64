#include "GamePauseMenu.h"
#include "GameSessionManager.h"
#include "SessionExit.h"
#include "SimDriver.h"
#include "UISceneButton.h"
#include "UISceneConsole.h"
#include "UISceneRadial.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
constexpr const char* alias="ingame_menu";
constexpr const char* wheel="rs_menu_wheel";
constexpr const char* actions[]{
    "MenuJoystickButtonHandler","RequestSaveGame","RequestEndGame","RequestResumeGame",
    "RequestLoadGame","RequestRestart","RequestOptions","UpdateToolTip"
};

int ToggleMainMenu(lua_State* L) {
    auto* binding=static_cast<GamePauseBinding*>(LuaBindingContext(L));
    if (binding && binding->menu) binding->menu->Toggle();
    if (!lua_gettop(L)) lua_pushnil(L);
    return 1;
}
constexpr LuaBinding luaToggle{"UIToggleMainMenu","UIToggleMainMenu - Activates the main menu in game.",ToggleMainMenu};
} // namespace

GamePauseBinding::GamePauseBinding(LuaInitGroups& groups,GamePauseMenu* target)
    : menu(target),toggle(groups.user,luaToggle,"<global>",nullptr,this) {}

GamePauseHost::GamePauseHost(SceneActions& table,SceneStack* stack):actions(table) {
    if (stack) {
        load=[stack](const char* key,const char* name){ return stack->Load(key,name); };
        remove=[stack](const char* key){ stack->Remove(key); };
    }
}
GamePauseHost::GamePauseHost(SceneRuntime& ui):GamePauseHost(ui.actions,&ui.stack) {
    focus=[&ui](Element* e){ ui.ticks.SetFocus(e); };
    refresh=[&ui](Element& e) {
        SceneButton button;
        button.device=ui.host.device;
        button.textures=&ui.textures;
        button.Refresh(e);
    };
}
void GamePauseHost::BindPlayer(UserWorldInput& input,CSimDriver& driver) {
    pause=[&input]{ input.RequestPause(); };
    resume=[&input]{ input.RequestResume(); };
    stopRecording=[&driver]{ driver.StopRecording(); };
    quit=[&driver]{ driver.QuitGame(); };
    eject=[&driver]{ driver.EjectOthers(); };
}

GamePauseMenu::~GamePauseMenu() { Shutdown(); }

bool GamePauseMenu::Initialize() {
    Shutdown();
    auto* scene=host.load?host.load(alias,alias):nullptr;
    if (scene) Bind(*scene,true);
    return ready;
}

void GamePauseMenu::Attach(Scene& scene) {
    if (panel==&scene) return;
    Shutdown();
    Bind(scene,false);
}

void GamePauseMenu::Bind(Scene& scene,bool take) {
    panel=&scene;
    owned=take;
    requested=false;
    ready=true;
    pending=std::make_shared<Pending>(Pending{this});
    host.transitions.SetVisible(scene,false);
    auto bind=[&](Action action) {
        auto count=host.actions.Size();
        host.actions.Bind(actions[action],[weak=std::weak_ptr<Pending>(pending),action]
                          (Element&,const MauiEvent& e,const std::string&) {
            auto p=weak.lock();
            return p && p->menu && p->menu->Dispatch(action,e);
        });
        if (host.actions.Size()!=count) bindings|=1u<<action;
    };
    if (host.controller) {
        bind(Button);
        if (auto* control=scene.Find(wheel))
            control->style.widget.Radial().sectors=12;                         // 0xbe1ae0
    }
    for (auto id:{Save,End,Resume,Load,Restart,Options,Tip}) bind(id);
}

void GamePauseMenu::Shutdown() {
    if (!ready) return;
    ready=false;
    pending->menu=nullptr;
    pending.reset();
    for (auto id:{Save,End,Load,Restart,Options,Resume,Tip,Button})
        if (bindings&(1u<<id)) host.actions.Unbind(actions[id]);
    bindings=0;
    const bool remove=owned;
    panel=nullptr;
    owned=false;
    if (remove && host.remove) host.remove(alias);
}

void GamePauseMenu::Disable(const char* name) {
    if (auto* e=panel->Find(name)) {
        e->enabled=false;
        if (host.refresh) host.refresh(*e);
        else SceneButton{}.Refresh(*e);
    }
}

void GamePauseMenu::Show(bool state) {
    if (!ready || (host.options && host.options->visible) || !panel) return;
    bool changed=requested!=state;
    requested=state;
    if (state && !host.hidden) {
        if (!host.multiplayer && changed && host.pause) host.pause();
        if (host.scoreboard && host.hideScoreboard) host.hideScoreboard();
        if (host.multiplayer || host.replay) {
            Disable("b_save");
            Disable("b_load");
        } else if (host.scenarioName.find("_TUT_")!=std::string::npos) Disable("b_save");
        if (host.replay || host.multiplayer) Disable("b_restart");
        host.transitions.SetVisible(*panel,true);
        if (host.multiplayer)
            if (auto* paused=panel->Find("label_paused")) paused->SetVisible(false);
    } else {
        host.transitions.SetVisible(*panel,false);
        if (!host.multiplayer && changed && host.resume) host.resume();
    }
    if (!host.controller) return;
    if (state && !host.hidden) {
        if (host.gestures) host.gestures(false);
        if (auto* e=panel->Find(wheel);e && host.focus) host.focus(e);
    } else {
        if (host.gestures) host.gestures(true);
        if (host.focus) host.focus(host.worldFocus);
    }
    if (host.worldInput) host.worldInput(!state);
}

void GamePauseMenu::Toggle() {
    if (host.hasSession) Show(!requested);
}

bool GamePauseMenu::Dispatch(Action id,const MauiEvent& event) {
    if (id==Button) {                                                          // 0xbe2180
        if (event.type!=MET_JoystickButtonRelease || event.button!=EMJB_B) return false;
        Show(false);
        return true;
    }
    if (!host.controller && event.keyCode!=1) return false;
    switch (id) {
    case Save: case Load: {                                                    // 0xbe22d0, 0xbe2ba0
        // Controller Save opens the overlay without closing the wheel.
        if (id!=Save || !host.controller) Show(false);
        auto* manager=host.current?host.current():nullptr;
        if (host.files) host.files(id==Load,manager?manager->IsCampaign():host.campaign);
        return false;
    }
    case End: case Restart:                                                    // 0xbe2470, 0xbe2760
        Confirm(id==Restart);
        return true;
    case Options:                                                              // 0xbe2a50
        Show(false);
        if (host.openOptions) host.openOptions();
        return false;
    case Resume:                                                               // 0xbe2d40
        Show(false);
        return true;
    default:                                                                   // 0xbe2e90
        return false;
    }
}

void GamePauseMenu::Confirm(bool restart) {
    if (!host.dialog) return;
    auto* manager=host.current?host.current():nullptr;
    bool campaign=manager?manager->IsCampaign():host.campaign;
    auto text=[&](const char* table,const char* key) {
        return host.localize?host.localize(table,key):std::string(key);
    };
    auto no=text(nullptr,"dialog_no");
    auto yes=text(nullptr,"dialog_yes");
    auto message=text("exit_dialog",restart?(campaign?"restart_sp":"message_restart"):
                                            (campaign?"endgame_sp":"message"));
    DialogRequest request;
    request.text=message.c_str();
    request.labels={yes.c_str(),no.c_str(),nullptr};
    request.pause=true;
    request.callbacks[0]=[weak=std::weak_ptr<Pending>(pending),restart] {
        auto p=weak.lock();
        if (!p || !p->menu) return;
        if (restart) p->menu->RestartGame();
        else p->menu->EndGame();
    };
    host.dialog(request);
}

void GamePauseMenu::EndGame() {
    auto* manager=host.current?host.current():nullptr;
    if (!manager || manager->IsCampaign()) {
        if (host.exit) host.exit->Request(7,false);
        else if (host.confirmedExit) host.confirmedExit();
        return;
    }
    if (host.hasArmy) {
        if (host.stopRecording) host.stopRecording();
        if (host.quit) host.quit();
    } else if (host.eject) host.eject();
    if (host.summary) host.summary();
}

void GamePauseMenu::RestartGame() {
    if (auto* manager=host.current?host.current():nullptr) {
        GSMGameData game;
        if (manager->ReadGame(game) && game.mUnknownD1) return;
    }
    if (host.phase) host.phase->RequestRestart();
    else if (host.confirmedRestart) host.confirmedRestart();
}
} // namespace Moho::ui
