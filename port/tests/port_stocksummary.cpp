#include "stock_frontend_native.h"
#include "stock_play_profile.h"
#include "stock_option_scripts.h"
#include "SoundLua.h"
#include "WorldViewSettings.h"
#include "CameraConsole.h"
#include "CameraList.h"
#include "CampaignSummary.h"
#include "CampaignMenu.h"
#include "ObjectiveHud.h"
#include "UserResearch.h"
#include <stdexcept>

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* path:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            DISK_GetFileSystem()->AddSearchPath(path,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};

struct Test : stockfrontend::Context {
    Console console;
    CameraList cameras;
    draw::CameraCommands cameraCommands{console,cameras};
    WorldViewConsole worldCommands{console};
    stockplay::OptionScripts settings{ui};
    MoviePlaybackHost movies{ui};
    MoviePlayback playback{movies};
    LuaInitGroups groups;
    UserArmy army;
    ui::ObjectiveHud goals;
    int tick=37230;
    float fraction=.25f;
    CampaignHost mission;
    GameSessionManager manager;
    CampaignSummaryHost host;
    CampaignSummary summary{host};
    LuaObject scenario;
    std::string next;
    bool submitted=false,started=false;
    explicit Test(CUserPrefs* data=nullptr,bool reload=false):Context(data) {
        console.Register(L);
        if (data) {
            SoundLuaBindings audio(groups);
            stockskirmish::BindReflected(L,[&] { groups.core.Apply(L);groups.user.Apply(L); });
            settings.Bind(L,playback);
        }
        if (!reload) EnsureUserProfile(L,"Player");
        Require(GetUserProfileName(L)=="Player","campaign player profile");
        // The victory script supplies the actual progress table. Detached
        // game panels only provide the inactive NIS and input hooks it uses.
        Script(R"lua(
local panels={
    ['/lua/ui/uiutil.lua']={},
    ['/lua/maui/bitmap.lua']={},
    ['/lua/ui/game/gamemain.lua']={IsNISMode=function() return false end},
}
for path,panel in pairs(panels) do
    panel.__moduleinfo={name=path,used_by={}}
    __modules[path]=panel
end
function UISetLockInput(value) inputLocked=value end
)lua");
        if (reload) return;
        Script(R"lua(
local prefs=import('/lua/user/prefs.lua')
local manager=import('/lua/ui/campaign/campaignmanager.lua')
local current=manager.campaignSequence.UEF[1]
assert(current=='SC2_CA_U01')
scenario={name=current,Options={Difficulty=2}}
prefs.SetToCurrentProfile('NoNis',true)
local campaign=prefs.GetFromCurrentProfile('campaign') or {}
campaign.UEF=campaign.UEF or {}
-- The PC serializer writes numeric keys as list entries. The actual
-- campaign manager creates all three difficulty slots before a win.
campaign.UEF[current]={{},{ScoreSummary={OverallPoints=100}}, {}}
prefs.SetToCurrentProfile('campaign',campaign)
manager.OperationVictory({
    campaignID='UEF',opKey=current,difficulty=2,success=true,allPrimary=true,allSecondary=false,
    ScoreSummary={OverallPoints=14752,OverallMedals=3,TimeStars=5,CombatStars=4,
                  ResearchStars=2,ObjectivesStars=1}
},true)
assert(inputLocked==false and prefs.GetCurrentProfile().campaign.UEF[current].success)
)lua");
        lua_getglobal(L,"scenario");
        scenario=LuaObject(L,-1);
        lua_pop(L,1);
        for (int i=0;i<9;++i) {
            auto& goal=goals.items.emplace_back(std::make_unique<ui::Objective>());
            goal->title="Objective "+std::to_string(i+1);
            goal->complete=i%2?"incomplete":"complete";
        }
        ui.ticks.clock=[] { return 3.; };
        host.Attach(ui);
        host.lua=L;
        host.prefs=&prefs;
        host.phase=&phase;
        host.exit=&exit;
        host.scenario=&scenario;
        host.objectives=&goals;
        host.mission=&mission;
        host.clock={&tick,&fraction};
        host.focusArmy=[this] { return &army; };
        mission.game.openSession=[this](const char* name,const char* path) -> GameSessionManager* {
            next=name;
            Require(std::string(path)=="/maps/SC2_CA_U02/SC2_CA_U02_scenario.lua","next operation path");
            GSMGameData game;
            GSMPlayerData local;
            local.mUnknown10=123;
            manager.Host(game,local);
            return &manager;
        };
        mission.game.elapsedTicks=[] { return 4000u; };
        mission.game.submitGame=[this](GameSessionManager& current,const GSMGameData& game,unsigned owner) {
            Require(&current==&manager && owner==123 && game.mUnknown48==next &&
                    game.mUnknown84=="Campaign" && game.mUnknown158==2 && game.mUnknown15C,
                    "next operation settings");
            submitted=true;
        };
        mission.game.start=[this](GameSessionManager& current,bool force) {
            started=&current==&manager && submitted && !force;
            return started;
        };
        summary.Register(groups);
        groups.user.Apply(L);
    }
    ui::Element& Control(const char* name) {
        auto* item=summary.scene->Find(name);
        if (!item) throw std::runtime_error(std::string("missing control ")+name);
        return *item;
    }
    void Click(ui::Element& item) {
        MauiEvent event;
        event.x=float(item.rect.x0+item.rect.x1)*.5f;
        event.y=float(item.rect.y0+item.rect.y1)*.5f;
        event.type=MET_ButtonPress;
        event.keyCode=1;
        auto* target=ui::PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        Require(target==&item,"summary button picking");
        ui.ticks.Dispatch(item,event);
        event.type=MET_ButtonRelease;
        ui.ticks.Dispatch(item,event);
    }
    void Reload() {
        Require(prefs.HasFile() && prefs.ReadInt("version.major",0)==1,"Profile version");
        Script(R"lua(
local prefs=import('/lua/user/prefs.lua')
assert(prefs.GetProfileCount()==1 and prefs.GetOption('wheel_sensitivity')==55)
local profile=prefs.GetCurrentProfile()
assert(profile.Name=='Player' and profile.NoNis)
local uef=profile.campaign.UEF
local win=uef.SC2_CA_U01
assert(win.success and win.allPrimary and not uef.SC2_CA_U02)
assert(win[1] and not win[1].ScoreSummary and win[3] and not win[3].ScoreSummary)
assert(win[2].ScoreSummary.OverallPoints==14752 and win[2].ScoreSummary.OverallMedals==3)
)lua");
        Require(settings.Apply(L),"Profile option callbacks");
        Require(std::abs(cameras.Defaults().settings.zoomAmount-.55f)<.0001f &&
                WorldViewSettings::keyboardPanSpeed==4860 && !WorldViewSettings::arrowKeysScrollView,
                "Saved camera settings");
        Require(!settings.hud.tipsEnabled && !settings.pad.GetStatus().vibrationEnabled,
                "Saved tooltip and controller settings");
        Script("assert(GetAudioLOD()==2)");
        CampaignMenu menu(command,mission);
        mission.lua=L;
        mission.load=[this](const char* alias,const char* name) { return ui.stack.Load(alias,name); };
        mission.remove=[this](const char* alias) { ui.stack.Remove(alias); };
        mission.preference=[this](const char* key) { return prefs.Read(key); };
        mission.preferenceInt=[this](const char* key,int value) { return prefs.ReadInt(key,value); };
        mission.bind=[&](const char* name,CampaignAction action) {
            ui.actions.Bind(name,[&menu,action](ui::Element& item,const MauiEvent& event,const std::string& arg) {
                return menu.Dispatch(action,event,&item,arg);
            });
        };
        mission.unbind=[this](const char* name) { ui.actions.Unbind(name); };
        menu.Initialize();
        Require(menu.operationsPerFaction==6,"Reload campaign catalog");
        menu.Activate(true);
        Require(menu.menu && menu.menu->visible,"Reload campaign scene");
        for (auto* id:{"progress_sc2_ca_u01","progress_sc2_ca_u02","progress_sc2_ca_u03"}) {
            auto* marker=menu.menu->Find(id);
            Require(marker && marker->enabled==(std::string(id)!="progress_sc2_ca_u03"),"Reload campaign buttons");
        }
        Require(menu.completed.count("SC2_CA_U02") && !menu.completed.count("SC2_CA_U03") &&
                !menu.completed.count("SC2_CA_I01"),"Reloaded campaign progress");
        menu.Shutdown();
        Require(!lua_gettop(L),"Reloaded profile stack");
        std::puts("Profile reopened with wheel 55, Prime Target 14752, Off Base available and U03 locked");
    }
    void Run(bool controller,unsigned width,unsigned height) {
        const auto actions=ui.actions.Size();
        host.controller=controller;
        ui.host.width=int(width);ui.host.height=int(height);
        ui.host.resolve=[=](const char* name) {
            auto* fs=DISK_GetFileSystem();
            auto path=ui::ScenePath(name,".win",controller,width,height,
                [fs](const char* candidate) { return fs->GetInfo(candidate); });
            std::printf("scene %s\n",path.c_str());
            return fs->Resolve(path.c_str());
        };
        phase={11,true,false};
        next.clear();
        submitted=started=false;
        Require(summary.Initialize(),"loading the campaign summary");
        Script("UIShowCampaignSummary()");
        Require(summary.active && summary.scene->visible,"summary visibility");
        Require(summary.difficulty==2 && summary.noNis && summary.operation=="SC2_CA_U01","operation profile");
        Require(Control("op_completed").visible && !Control("op_failed").visible,"completion badges");
        Require(Control("label_score").style.text=="14752","operation score");
        Require(Control("obj_1_label").style.text=="Objective 1","objective label");
        Require(Control("obj_1_check").visible && !Control("obj_2_check").visible,"completion checks");
        Require(Control("label_title").style.text=="OPERATION: Prime Target","localized operation title");
        Require(Control("label_difficulty").style.text=="DIFFICULTY: NORMAL","localized difficulty");
        Require(Control("rank_overall_3").style.textures[0].find("medal_silver.dds")!=std::string::npos,
                "difficulty medal");
        Require(Control("rating_obj_1").style.textures[0]!=Control("rating_obj_2").style.textures[0],
                "objective stars");
        Require(Control("label_time").style.text.find("01:02:03")!=std::string::npos,"elapsed time");
        auto& button=Control(controller?"start":"btn_nextop");
        Require(button.visible,"next operation button");
        if (controller) {
            Require(ui.ticks.navigation && ui.ticks.focus==&Control("g_summary"),"controller focus");
            Require(Control("summ_objtitle").style.text=="OBJECTIVES: 5/9 Completed","objective count");
            MauiEvent e;
            e.type=MET_JoystickAnalogMotion;
            e.sampleY=-16000;
            ui.ticks.Dispatch(*ui.ticks.focus,e);
            Require(Control("obj_1_label").style.text=="Objective 2","controller objective scroll");
            e.type=MET_JoystickButtonRelease;
            e.button=EMJB_Start;
            ui.ticks.Dispatch(*ui.ticks.focus,e);
        } else {
            Click(Control("obj_uparrow"));
            Require(Control("obj_1_label").style.text=="Objective 2","objective scroll");
            Click(Control("obj_dnarrow"));
            Require(Control("obj_1_label").style.text=="Objective 1","objective scroll back");
            Click(button);
        }
        Require(started && next=="SC2_CA_U02" && phase.phase==13 && !summary.active,"next operation event");
        std::printf("%s, score %s, next %s\n",Control("label_title").style.text.c_str(),
                    Control("label_score").style.text.c_str(),next.c_str());
        summary.Shutdown();
        Require(!ui.stack.Find("campaign_summary") && ui.actions.Size()==actions,"summary teardown");
        Require(!lua_gettop(L),"summary Lua balance");
    }
};
} // namespace

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Mount files;
        if (argc==2) {
            bool read=std::string(argv[1])=="--read-profile";
            Require(read || std::string(argv[1])=="--write-profile","profile test option");
            Require(std::filesystem::exists("x64-profile")==read,"separate profile test folder");
            stockplay::MenuPreferences local(std::filesystem::current_path()/"gamedata",true);
            Test test(&local.Open(),read);
            Require(&local.Open()==&test.prefs && test.prefs.HasFile(),"Shared profile");
            if (read) {
                test.Reload();
            } else {
                test.Run(false,1280,720);
                Require(std::filesystem::is_regular_file(std::filesystem::u8path(test.prefs.FileName())),
                        "Victory saves the player profile");
                test.Script(R"lua(
local prefs=import('/lua/user/prefs.lua')
prefs.SetOption('wheel_sensitivity',55)
prefs.SetOption('keyboard_pan_speed',4860)
prefs.SetOption('arrow_keys_pan_main_view',0)
prefs.SetOption('tooltips',false)
prefs.SetOption('joystick_vibration',false)
prefs.SetOption('fidelity',2)
SavePreferences()
)lua");
                Require(test.prefs.SavePending() && test.cameras.Defaults().settings.zoomAmount==.55f,
                        "Pending option and active camera edit");
                local.Flush();
                Require(!test.prefs.SavePending(),"Option saved during frame");
                std::puts("Saved Prime Target victory and wheel 55");
            }
            return 0;
        }
        Require(argc==1,"summary arguments");
        Test test;
        test.Run(false,1280,720);
        test.Run(true,1280,720);
        test.Run(true,640,480);
        std::puts("stocksummary passed");
        return 0;
    } catch (const std::exception& problem) {
        std::fprintf(stderr,"stocksummary: %s\n",problem.what());
        return 1;
    }
}
