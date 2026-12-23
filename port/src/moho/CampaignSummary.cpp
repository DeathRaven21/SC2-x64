#include "CampaignSummary.h"
#include "AniLuaInternal.h"
#include "CampaignGameData.h"
#include "GameSessionManager.h"
#include "SessionExit.h"
#include "UISceneConsole.h"
#include "UserPrefs.h"

namespace Moho {
namespace {
struct Entry { const char* name;CampaignSummaryAction action; };
constexpr Entry callbacks[]{
    {"StartNextOp",CampaignSummaryAction::Next},
    {"ScrollObjectivesUp",CampaignSummaryAction::Up},
    {"ScrollObjectivesDown",CampaignSummaryAction::Down},
    {"QuitToMainMenu",CampaignSummaryAction::MainMenu},
    {"RestartOp",CampaignSummaryAction::Restart},
    {"SummaryJoystickAnalogHandler",CampaignSummaryAction::Analog},
    {"SummaryJoystickButtonHandler",CampaignSummaryAction::Button}
};
constexpr auto alias="campaign_summary";
int ShowSummary(lua_State* L) {
    static_cast<CampaignSummary*>(LuaBindingContext(L))->Show();
    return 1;
}
const LuaBinding showBinding{"UIShowCampaignSummary",
    "UIShowCampaignSummary - Shows the campaign summary screen.",ani_lua::Invoke<ShowSummary>};
}

void CampaignSummaryHost::Attach(ui::SceneRuntime& runtime) {
    actions=&runtime.actions;
    navigation=&runtime.ticks.navigation;
    load=[&runtime](const char* name,const char* file) { return runtime.stack.Load(name,file); };
    remove=[&runtime](const char* name) { runtime.stack.Remove(name); };
    focus=[&runtime](ui::Element* target) { runtime.ticks.SetFocus(target); };
    text=[&runtime](const char* group,const char* key) { return runtime.scripts.Text(key,group); };
    device=runtime.host.device;
    textures=&runtime.textures;
    movie=[&runtime](ui::Element& item) { return runtime.movie?runtime.movie(item):nullptr; };
}

CampaignSummary::~CampaignSummary() { Shutdown(); }

void CampaignSummary::Register(lua_State* L) {
    RegisterLuaBindings(L,&showBinding,1,this);
}

void CampaignSummary::Register(LuaInitGroups& groups) {
    binding=std::make_unique<CScrLuaBinder>(groups.user,showBinding,"<global>",nullptr,this);
}

bool CampaignSummary::Initialize() {
    if (initialized) return true;
    if (!host.load || !host.actions) return false;
    scene=host.load(alias,"frontend_summary_sp");
    if (!scene) return false;
    host.transitions.SetVisible(*scene,false);
    active=false;
    scroll=0;
    pad=host.controller;
    for (int j=pad?5:0;j<(pad?7:5);++j) {
        auto entry=callbacks[j];
        host.actions->Bind(entry.name,[this,entry](ui::Element&,const MauiEvent& event,const std::string&) {
            return Dispatch(entry.action,event);
        });
    }
    initialized=true;
    return true;
}

void CampaignSummary::Shutdown() {
    if (!initialized) return;
    for (int j=pad?5:0;j<(pad?7:5);++j) host.actions->Unbind(callbacks[j].name);
    if (host.remove) host.remove(alias);
    scene=nullptr;
    operation.clear();
    initialized=false;
}

void CampaignSummary::Show() {
    if (host.beforeShow) host.beforeShow();
    Activate(true);
}

void CampaignSummary::Activate(bool value) {
    if (!scene) return;
    active=value;
    if (value) {
        if (host.endPrompt) host.endPrompt();
        host.transitions.SetVisible(*scene,true);
        if (host.captureInput) host.captureInput();
        if (host.prefs) {
            if (host.prefs->HasFile()) host.prefs->Save();
            if (!host.prefs->Corrupted() && host.afterSave) host.afterSave();
        }
        if (host.capture) host.capture();
        else Capture();
        if (host.refresh) host.refresh();
        else Refresh();
        if (pad && host.focus) host.focus(scene->Find("g_summary"));
        auto* button=scene->Find(pad?"start":"btn_nextop");
        std::string next;
        bool available=NextOperation(next);
        if (button) button->SetVisible(available);
        if (pad && host.stopMotors) host.stopMotors(2.f);
        if (host.pause) host.pause();
    } else host.transitions.SetVisible(*scene,false);
    if (pad) {
        if (host.navigation) *host.navigation=value;                             // 0xbc1280
        if (host.gameplayInput) host.gameplayInput(!value);
    }
}

void CampaignSummary::Step(int delta) {
    if (delta<0) {
        if (!scroll) return;
        --scroll;
    } else {
        if (unsigned(scroll)+6>=ObjectiveCount()) return;
        ++scroll;
    }
    if (host.refreshObjectives) host.refreshObjectives();
    else RenderObjectives();
}
void CampaignSummary::Quit() {
    Activate(false);
    if (host.exit) host.exit->Request(7,false);
}
void CampaignSummary::Restart() {
    Activate(false);
    if (host.phase) host.phase->RequestRestart();
}
void CampaignSummary::Start() {
    std::string next;
    if (!NextOperation(next)) return;
    if (host.phase) host.phase->RequestExit();
    if (host.launch) host.launch(next);
    else LaunchNext(next);
}

bool CampaignSummary::LaunchNext(const std::string& next) {
    Activate(false);
    if (host.focus) host.focus(nullptr);
    if (!host.mission) return false;
    auto& mission=*host.mission;
    if (campaign::Current(mission)) {
        if (mission.closeSession) mission.closeSession(*mission.session,true);
        mission.session=nullptr;
    }
    GSMGameData game;
    if (!campaign::PrepareGame(mission,game,next,difficulty,noNis)) return false;
    if (!campaign::Current(mission)) return false;
    unsigned source=mission.session->LocalPlayer().mUnknown10;
    auto& services=mission.game;
    if (services.submitGame) services.submitGame(*mission.session,game,source);
    else mission.session->SubmitGame(game,source);
    if (!campaign::Current(mission)) return false;
    return services.start?services.start(*mission.session,false):mission.session->Launch(false);
}

bool CampaignSummary::Dispatch(CampaignSummaryAction which,const MauiEvent& event) {
    switch (which) {
    case CampaignSummaryAction::Next:
        if (!pad && event.keyCode!=1) return false;
        Start();
        break;
    case CampaignSummaryAction::Up: if (event.keyCode==1) Step(1); break;
    case CampaignSummaryAction::Down: if (event.keyCode==1) Step(-1); break;
    case CampaignSummaryAction::MainMenu: if (event.keyCode==1) Quit(); break;
    case CampaignSummaryAction::Restart: if (event.keyCode==1) Restart(); break;
    case CampaignSummaryAction::Analog:
        if (event.sampleY>0x1ea9) Step(-1);
        else if (event.sampleY< -0x1ea9) Step(1);
        break;
    case CampaignSummaryAction::Button:
        if (event.type==MET_JoystickButtonRelease) {
            if (event.button==EMJB_B) Quit();
            else if (event.button==EMJB_Y) Restart();
            else if (event.button==EMJB_Start) Start();
        }
        break;
    }
    return true;
}
} // namespace Moho
