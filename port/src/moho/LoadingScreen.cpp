#include "LoadingScreen.h"
#include "FrontendSession.h"
#include "GameSessionManager.h"
#include "Localization.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "SessionExit.h"
#include "SharedRandom.h"
#include "SoundManager.h"
#include "UISceneConsole.h"
#include "UISceneMovie.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr auto tipsFile="/lua/ui/loading_tips.lua";
std::string FieldText(const LuaObject& table,const char* key) {
    auto field=LuaRawField(table,key);
    if (!field.Push()) return {};
    auto* state=field.State();
    const char* value=lua_tostring(state,-1);
    std::string result=value?value:"";
    lua_pop(state,1);
    return result;
}
} // namespace

thread_local LoadingScreen* LoadingScreen::current=nullptr;

LoadingScreen::~LoadingScreen() {
    if (current==this) Shutdown();
}

void LoadingScreen::Play(const char* name,SoundHandle& handle) {
    if (host.play) host.play(name,handle);
    else if (SoundManager::Get().GetEvent(name,handle)) handle.Start();
}

void LoadingScreen::Show(const std::string& movie) {
    Initialize(movie);
    Activate(true);
    host.runtime.SetInputDisabled(true);
}

void LoadingScreen::LoadComplete() {
    SetReady(true);
    if (enabled) Continue();
    host.runtime.SetInputDisabled(false);
}

void LoadingScreen::Initialize(const std::string& path) {
    auto& runtime=host.runtime;
    enabled=true;
    visible=completed=false;
    transition->store(false);
    panel=runtime.stack.Load("loading_screen","loading_screen");
    if (!panel) return;
    host.transitions.SetVisible(*panel,false);
    current=this;
    runtime.ticks.Register(Tick);
    if (auto* control=panel->Find("movie_bg");control && runtime.movie)
        if (auto* movie=runtime.movie(*control)) {
            movie->Open(path.c_str(),true,false);
            if (movie->player) movie->Play();
        }
    if (host.evict) {
        host.evict(path.c_str());
        host.evict("/movies/UEF_load.usm");
        host.evict("/movies/illuminate_load.usm");
        host.evict("/movies/cybran_load.usm");
    }
    auto settings=LuaImportedField(host.state,tipsFile,"loading_settings");
    auto seconds=LuaRawField(settings,"tip_refresh_seconds");
    if (seconds.Push()) {
        interval=float(lua_tonumber(host.state,-1));
        lua_pop(host.state,1);
    }
    remaining=0;
    runtime.actions.Bind("PlayerReady",[this](auto&,auto&,auto&) {
        Continue();
        return true;
    });
    runtime.actions.Bind("LoadingScreenButtonHandler",[this](auto&,const MauiEvent& event,auto&) {
        if (event.button==EMJB_A) Continue();
        return true;
    });
    completed=false;
    enabled=true;
    if (ready) ShowReady();
    ready=false;
    host.exit.Subscribe(Exit);
    host.exit.SubscribeGame(GameChanged);
}

void LoadingScreen::Shutdown() {
    auto& runtime=host.runtime;
    host.exit.Unsubscribe(Exit);
    host.exit.UnsubscribeGame(GameChanged);
    runtime.actions.Unbind("PlayerReady");
    runtime.actions.Unbind("LoadingScreenButtonHandler");
    runtime.stack.Remove("loading_screen");
    panel=nullptr;
    runtime.ticks.Unregister(Tick);
    if (current==this) current=nullptr;
    pending=ready=false;
    runtime.SetInputDisabled(false);
    sound.Stop(false);
}

void LoadingScreen::Activate(bool value) {
    if (!panel) return;
    if (host.command) host.command(value?"ren_Oblivion true":"ren_Oblivion false");
    if (!value) sound.ResetParameters();
    host.transitions.SetVisible(*panel,value);
    if (value) {
        auto settings=LuaImportedField(host.state,"/lua/ui/frontendsettings.lua","frontend_settings");
        auto music=LuaRawField(settings,"music");
        Play(FieldText(music,"loading").c_str(),sound);
        player=~0u;
    } else if (host.controller) host.runtime.ticks.SetFocus(host.worldFocus);
    visible=value;
}

void LoadingScreen::Exit(int reason) {
    if (reason==4 && current && current->host.profileChanged) *current->host.profileChanged=true;
}

void LoadingScreen::Tick(float delta) {
    if (!current) return;
    if (current->pending) current->Shutdown();
    else current->UpdateTip(delta);
}

void LoadingScreen::UpdateTip(float delta) {
    remaining-=delta;
    if (!(remaining<=0)) return;
    auto tips=LuaImportedField(host.state,tipsFile,"loading_tips");
    // The PC code compares against a zero-initialized word at 0x18f4098.
    // It never writes back the chosen index, so consecutive tips can repeat.
    unsigned index;
    do {
        auto end=LuaTableCount(tips)+1;
        index=host.random?host.random(1,end):SharedRandom::Get().Integer(1,end);
    } while (!index);
    if (auto* label=panel->Find("label_tip")) {
        auto key="tip_"+std::to_string(index);
        label->style.text=LOC(host.state,FieldText(tips,key.c_str()).c_str());
    }
    remaining=interval;
}

void LoadingScreen::ShowReady() {
    if (!panel) return;
    if (auto* complete=panel->Find("g_load_complete")) complete->SetVisible(true);
    if (auto* tip=panel->Find("label_tip")) tip->SetVisible(false);
    if (!host.blocked) {
        if (host.pause) host.pause(true);
        if (host.reloadKeys) host.reloadKeys(false);
    }
}

void LoadingScreen::SetEnabled(bool value) {
    enabled=value;
    if (enabled && ready) ShowReady();
}

void LoadingScreen::Raise() {
    if (panel) host.runtime.stack.Raise(panel);
}

void LoadingScreen::SetReady(bool value) {
    ready=value;
    if (!ready) return;
    SoundHandle click;
    Play("SC2/UI/Controller/snd_UI_controler_Mouse_Click_attack",click);
    Raise();
    if (host.controller && panel)
        if (auto* movie=panel->Find("movie_bg")) host.runtime.ticks.SetFocus(movie);
    if (enabled) ShowReady();
}

void LoadingScreen::Continue() {
    if (!enabled || !ready) return;
    Activate(false);
    pending=completed=true;
    transition->store(true);
    if (!host.blocked) {
        if (host.pause) host.pause(false);
        if (host.reloadKeys) host.reloadKeys(true);
    }
    if (player==~0u || !host.sessions) return;
    GSMGameData game;
    auto* session=host.sessions->Current();
    if (!session || !session->ReadGame(game)) return;
    auto* record=GameSessionManager::FindPlayer(game,player);
    if (record && !record->mUnknown2B && record->mUnknown2A && host.notice)
        host.notice(record->mUnknown40.c_str());
}
} // namespace Moho
