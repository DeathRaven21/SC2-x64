#include "Scoreboard.h"
#include "AniLuaInternal.h"
#include "FactionFlag.h"
#include "GameSessionManager.h"
#include "Localization.h"
#include "UISceneConsole.h"
#include "UserFrameServices.h"
#include "WorldViewGestures.h"
#include "gpg/ByteString.h"

namespace Moho::ui {
namespace {
constexpr const char* actions[]{"RequestMuteToggle","CollapseScore","RequestBet",
                                "ScoreButtonHandler","ScoreAnalogHandler","CloseScoreMenu"};
constexpr const char* sceneName="ingame_scoreboard";
const char* Alias(bool pad) { return pad?"score":"pc_ingame_scoreboard"; }
int UpdateScore(lua_State* L) {
    int value=LuaArgument(L,2).ToInteger();
    int index=LuaArgument(L,1).ToInteger();
    static_cast<Scoreboard*>(LuaBindingContext(L))->SetScore(int(unsigned(index)-1),value);
    return 0;
}
int ToggleScore(lua_State* L) {
    static_cast<Scoreboard*>(LuaBindingContext(L))->ToggleFromScript();
    return 0;
}
const LuaBinding bindings[]{
    {"UpdateUIScore","UpdateUIScore - Updates the score for a particular player index.",
        ani_lua::Invoke<UpdateScore>},
    {"UIToggleScoreboard","UIToggleScoreboard - Called when scoreboard toggle is requested ",
        ani_lua::Invoke<ToggleScore>}
};
}

void ScoreboardHost::Attach(SceneRuntime& runtime) {
    actions=&runtime.actions;
    device=runtime.host.device;
    textures=&runtime.textures;
    navigation=&runtime.ticks.navigation;
    load=[&runtime](const char* name,const char* file) { return runtime.stack.Load(name,file); };
    remove=[&runtime](const char* name) { runtime.stack.Remove(name); };
    focus=[&runtime](Element* item) { runtime.ticks.SetFocus(item); };
    text=[&runtime](const char* group,const char* key) { return runtime.scripts.Text(key,group); };
}

Scoreboard::~Scoreboard() { Shutdown(); }

void Scoreboard::Register(lua_State* L) {
    RegisterLuaBindings(L,bindings,2,this);
}

void Scoreboard::RegisterToggle(lua_State* L) {
    RegisterLuaBindings(L,bindings+1,1,this);
}

void Scoreboard::Register(LuaInitGroups& groups) {
    updateBinding=std::make_unique<CScrLuaBinder>(groups.user,bindings[0],"<global>",nullptr,this);
    toggleBinding=std::make_unique<CScrLuaBinder>(groups.user,bindings[1],"<global>",nullptr,this);
}

void Scoreboard::Bind() {
    for (unsigned i=pad?3:0;i<(pad?5u:3u);++i)
        host.actions->Bind(actions[i],[this,i](Element& source,const MauiEvent& event,const std::string&) {
            return Dispatch(i,source,event);
        });
}

bool Scoreboard::Initialize() {
    if (scene) return true;
    active=multiplayer=false;
    selected=0;
    if (Campaign() || !Frames() || !host.load || !host.actions) return false;
    pad=host.controller;
    scene=host.load(Alias(pad),sceneName);
    if (!scene) return false;
    Bind();
    if (!pad) {
        ping=scene->Find("label_ping");
        sim=scene->Find("label_sim");
        title=scene->Find("label_scoreboard");
        challenge=scene->Find("g_challenge");
        challengeButton=scene->Find("b_challenge");
        challengeLabel=scene->Find("label_challenge");
        challengeBack=scene->Find("bg_challenge");
        challengeFrame=scene->Find("challenge_bg");
        multiplier=scene->Find("label_multiplier_number");
    }
    host.transitions.SetVisible(*scene,false);
    Populate();
    return true;
}

void Scoreboard::Shutdown() {
    if (!scene) return;
    if (listener) Listen(false);
    // The controller removes CloseScoreMenu as well as its two registered actions.
    for (unsigned i=pad?3:0;i<(pad?6u:3u);++i) host.actions->Unbind(actions[i]);
    if (host.remove) host.remove(Alias(pad));
    scene=nullptr;
    active=false;
    ping=sim=title=card=challenge=challengeButton=challengeLabel=nullptr;
    challengeBack=challengeFrame=multiplier=nullptr;
    rows={};
    order.clear();
    byArmy.clear();
    players.clear();
}

void Scoreboard::Activate(bool state) {
    if (Campaign() || !scene) return;
    active=state;
    auto* frames=Frames();
    if (!frames) return;
    multiplayer=Multiplayer();
    GSMGameData game;
    if (auto* manager=Manager()) manager->ReadGame(game);
    for (auto& entry:game.mPlayers) {
        auto& player=entry.second;
        if (player.mUnknown2B) continue;
        int index=player.mUnknown14;
        auto* record=Player(index);
        if (!record || unsigned(index)>=rows.size()) continue;
        record->player=player.mUnknown2A?int(player.mUnknown10):-1;
        record->army=index;
        record->team=player.mUnknown24;
        record->flag=FactionFlag(host.lua,player.mUnknown29,player.mUnknown1C,host.reader);
        auto& row=rows[index];
        Image(row.teamColor,record->flag.c_str());
        row.army=index;
        if (!pad && row.ping && row.sim) {
            row.ping->SetVisible(multiplayer);
            row.sim->SetVisible(multiplayer);
        }
    }
    Refresh();
    if (state && !frames->uiHidden) {
        if (challenge) challenge->SetVisible(CanChallenge());
        Listen(true);
        if (pad) {
            if (host.focus) host.focus(scene->Find("bg"));
            if (host.navigation) *host.navigation=true;
            if (selected>0) Highlight(selected,false);
            selected=0;
            Highlight(0,true);
            Card(1);
        }
        host.transitions.SetVisible(*scene,true);
        if (!pad) {
            if (ping) ping->SetVisible(multiplayer);
            if (sim) sim->SetVisible(multiplayer);
            std::string caption;
            auto* victory=game.mVictory.c_str();
            if (gpg::ByteString::StartsWithNoCase(victory,"demoralization"))
                caption=host.text?host.text("search_options","demoralization"):"demoralization";
            else if (gpg::ByteString::StartsWithNoCase(victory,"domination"))
                caption=host.text?host.text("search_options","domination"):"domination";
            else caption=LOC(host.lua,"<LOC lobui_0128>Infinite War");
            if (!caption.empty()) Label(title,caption);
        }
        if (host.hideWorld) host.hideWorld(true);
        else if (host.gestures && host.panel) host.gestures->Hide(*host.panel);
    } else {
        Listen(false);
        if (pad && host.focus) host.focus(host.defaultFocus);
        host.transitions.SetVisible(*scene,false);
        if (host.hideWorld) host.hideWorld(false);
        else if (host.gestures && host.panel) host.gestures->Show(*host.panel);
    }
}

void Scoreboard::Toggle() {
    if (active) {
        Activate(false);
        if (host.play) host.play("SC2/SC2/Interface/HUD/snd_UI_HUD_Score_window_close");
    } else {
        if (host.play) host.play("SC2/SC2/Interface/HUD/snd_UI_HUD_Score_window_open");
        Activate(true);
    }
}
void Scoreboard::ToggleFromScript() {
    auto* current=Current();
    if (current && !current->IsCampaign()) Toggle();
}
} // namespace Moho::ui
