#include "stock_campaign_launch.h"
#include "stock_campaign_catalog.h"
#include "stock_campaign_user.h"
#include "stock_objective.h"
#include "../src/moho/TransmissionView.h"
#include <cmath>

namespace {
using namespace Moho;
using namespace stockcampaign;
using stockskirmish::Script;

// Use the launched manager and the shipped key actions after the opening.
// Count the Lua console requests too. A fixed-speed client alone would hide
// a broken campaign guard because it ignores all rate changes.
void CampaignTimeKeys(stockworld::Session& view) {
    auto* L=view.L;
    auto& keys=UIKeyMap::Get();
    keys.Clear();
    Require(keys.Initialize(L) && keys.Parse("Pause")==0x13 && keys.Parse("NumPlus")==0x6b &&
            keys.Parse("NumMinus")==0x6d,"campaign time keys");
    auto key=[&](int code,unsigned flags=0) {
        MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(code),code,false,false,false};
        keys.HandleKey(event,flags);
    };
    Script(L,R"lua(
assert(SessionIsCampaign() and not SessionIsReplay() and not DebugFacilitiesEnabled())
assert(not WorldIsLoading() and not import('/lua/ui/game/gamemain.lua').supressExitDialog)
local owner=import('/lua/ui/uimain.lua')
assert(type(owner.IncreaseGameSpeed)=='function' and type(owner.DecreaseGameSpeed)=='function')
local execute=ConExecute
local calls=0
function ConExecute(cmd,...)
    if cmd=='WLD_IncreaseSimRate' or cmd=='WLD_DecreaseSimRate' then calls=calls+1 end
    return execute(cmd,...)
end
function checkCampaignRate()
    ConExecute=execute
    checkCampaignRate=nil
    assert(calls==0 and SessionIsActive() and not SessionIsPaused())
end
)lua");
    const auto speed=view.client.clients.GameSpeed();
    key(0x6b);
    key(0x6d);
    Script(L,"checkCampaignRate()");
    key(0x13);
    key(0x13,0x40000000);
    Script(L,"assert(SessionIsPaused())");
    Require(view.input.pause.depth==1 && view.input.pause.beat==view.driver.mBeat,"campaign pause");
    key(0x13);
    Script(L,"assert(not SessionIsPaused())");
    Require(!view.input.pause.depth && view.client.clients.GameSpeed()==speed && !lua_gettop(L),
            "campaign resume and speed guard");
    keys.Clear();
    std::puts("campaign manager blocked speed changes and Pause returned to play");
}

void VerifyCommander(Sim& sim,const stockworld::Session& view,const Mission& mission) {
    auto* L=sim.mLua;
    const char* expr="return ScenarioInfo.PLAYER_CDR:GetEntityId()";
    Require(!gpg::LoadLuaChunk(L,expr,"@commander") && !lua_pcall(L,0,1,0) && lua_isnumber(L,-1),
            "missing campaign commander");
    EntId id{unsigned(lua_tointeger(L,-1))};
    lua_pop(L,1);
    auto& unit=stockskirmish::Actor(sim,id.value);
    auto& name=unit.GetUnitBlueprint()->mBlueprintId;
    std::printf("commander %s entity %u bones %d\n",name.c_str(),id.value,int(unit.BoneCount()));
    Require(name==mission.commander && unit.mVariable.mScmResource && unit.BoneCount()>0,
            "wrong faction or missing commander model");
    auto* user=view.receiver.FindUnit(id);
    Require(user && !user->mDead && user->mQueue,"missing commander on player side");
}

void Play(LaunchHost& host,SessionLaunch& launch,RRuleGameRulesImpl& rules,CDiskWatchHost& watch,
          const Mission& mission,bool skip) {
    stockskirmish::Errors errors;
    auto& info=*launch.mInfo->AsNew();
    const auto scenario=info.mScenarioInfo;
    const auto teams=info.mTeamInfo;
    info.mMap=STIMap::LoadTerrain(launch.mName.c_str());
    Require(bool(info.mMap),"load campaign terrain");
    info.mUnknown6c="us";
    SimBoot boot;
    SimInit init;
    init.groups=&host.groups;
    init.mapName=launch.mName.c_str();
    SimSessionOptions options;
    options.watch=&watch;
    boot.Launch(info,rules,init,options);
    auto& sim=boot.State();
    Require(!errors.count && !sim.mTick && sim.mArmies.size()==mission.armies,"campaign initialization");
    Require(info.mScenarioInfo==scenario && info.mTeamInfo==teams,"campaign launch data changed");
    Script(sim.mLua,R"lua(
        assert(not UIGetTransitionToGame())
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
        assert(ScenarioInfo.type=='campaign')
    )lua");
    Script(sim.mLua,skip?"assert(ScenarioInfo.Options.NoNIS)":"assert(not ScenarioInfo.Options.NoNIS)");
    {
        freshproduction::LocalClient client(sim,std::move(launch.mClients));
        client.launch=&info;
        client.initialFrame=false;
        stockworld::Session view(sim,client);
        view.launch.manager=launch.mManager;
        CTaskStage tasks;
        UIWorldMeshBindings meshes(view.groups);
        meshes.context.rules=sim.mRules;
        ConfigurePlayer(host,view,tasks);
        CheckCampaignResearch(sim.mLua,view.L);
        view.BindSpeedKeys();
        view.profile.Initialize(view.L);
        auto* L=view.L;
        const bool tutorial=std::string(mission.faction)=="Tutorial";
        if (tutorial) ConfigureTutorial(L);
        stockobjective::Assets sheets;
        ui::ScenePainter painter(sheets);
        if (!painter.Initialize(L)) throw std::runtime_error(painter.Error());
        ui::ObjectiveView objectivesView(L,view.objectives,painter);
        if (!objectivesView.Load(1366,768,nullptr,nullptr))
            throw std::runtime_error(objectivesView.Error());
        int frames=0,ready=0,firstDialogue=0,firstObjective=0,active=0;
        int requests=0,voices=0,transmissions=0,visible=0,lines=0,evictions=0;
        ui::TransmissionView pip(L,painter,nullptr);
        if (!pip.Load(1366,768)) throw std::runtime_error(pip.Error());
        // The player receives the actual Lua forms. Control scheduling,
        // sound events and file-cache operations stay local to this test.
        auto& services=pip.Services();
        services.start=[](auto request) {
            request();
            return [] { return true; };
        };
        services.preload=[&](const char* file) {
            Require(file && *file,"missing preload path");
            ++requests;
        };
        services.evict=[&](const char*) { ++evictions; };
        services.acquire=[&](const char* cue,SoundHandle&) {
            auto& panel=pip.State();
            Require(std::isfinite(panel.remaining),"missing video duration");
            if (!transmissions)
                std::printf("first pip %d %s %s %.4f %s len %zu\n",frames,panel.Path().c_str(),cue,
                            panel.remaining,panel.name->style.text.c_str(),panel.dialog->style.text.size());
            ++transmissions;
            return true;
        };
        services.play=[&](SoundHandle&) { ++voices; };
        pip.Register();
        int updates=0,cinematics=0;
        client.onFrame=[&](const SimFrame& frame) {
            ++frames;
            Require(frame.mTick==sim.mTick && frame.mTick==frames,"missing campaign frame");
            if (frames==1) {
                std::printf("first frame %zu units %zu entities %zu armies\n",frame.mNewUnits.size(),
                            frame.mNewEntities.size(),frame.mNewArmies.size());
                Require(frame.mNewUnits.size()==mission.firstUnits && frame.mNewEntities.size()==mission.firstEntities &&
                        frame.mNewArmies.size()==mission.armies && !frame.mSync.empty(),"first publication");
            }
            view.receiver.Apply(frame);
            if (lua_gettop(L)) {
                auto* message=lua_tostring(L,-1);
                throw std::runtime_error(message?message:"unbalanced player stack");
            }
            tasks.Tick();
            view.state.Tick();
            view.driver.mBeat=frame.mBeat+1;
            if (!frame.mSync.empty()) {
                // UserFrameServices already decoded this packet into the user VM.
                lua_getglobal(L,"Sync");
                Require(lua_istable(L,-1),"missing published sync table");
                auto field=[L](const char* key) {
                    lua_getfield(L,-1,key);
                    const int value=lua_isnil(L,-1)?-1:lua_toboolean(L,-1);
                    lua_pop(L,1);
                    return value;
                };
                if (!firstDialogue && field("PlayMFDMovie")==1) firstDialogue=frames;
                if (field("PlayMovies")==1) ++cinematics;
                if (field("ObjectivesUpdateTable")==1) ++updates;
                if (field("DeactivateUI")==0 && !active) active=frames;
                const bool permit=field("LoadAllowPlayerReady")==1;
                lua_pop(L,1);
                if (permit) {
                    Require(!ready && host.screen.enabled && host.screen.ready && !host.screen.completed,
                            "wrong loading prompt state");
                    auto* panel=host.screen.panel;
                    auto* group=panel?panel->Find("g_load_complete"):nullptr;
                    Require(group && group->visible,"missing continue prompt");
                    host.Click(*panel,"PlayerReady");
                    Require(host.screen.completed,"loading action ignored");
                    Script(L,"assert(UIGetTransitionToGame())");
                    host.screen.Shutdown();
                    ready=frames;
                }
            }
            if (!firstObjective && !view.objectives.items.empty()) firstObjective=frames;
            objectivesView.Tick(nullptr,.1f,!active);
            pip.Tick(.1f);
            if (pip.Visible()) {
                ++visible;
                if (!pip.State().text.lines.empty()) ++lines;
            }
            host.movie.Update();
            Require(view.receiver.tick==frames && !errors.count,"campaign callback failure");
        };
        const int minimum=skip?150:650;
        const int limit=skip?300:1800;
        while (frames<limit) {
            client.Advance();
            if (active && frames==active) CampaignTimeKeys(view);
            Require(!sim.mStopped && !lua_gettop(sim.mLua) && !lua_gettop(L),"mission stopped or leaked script values");
            if (frames>=minimum && active && firstDialogue && firstObjective &&
                frames>=active+80 && frames>=firstObjective+80) break;
        }
        std::printf("ready %d dialogue %d objective %d active %d updates %d frames %d\n",
                    ready,firstDialogue,firstObjective,active,updates,frames);
        Require(ready==mission.ready && firstDialogue>ready && firstObjective>ready && active>ready,
                "missing mission startup phase");
        Require(sim.mTick==frames && frames>=minimum && frames>=active+80 && frames>=firstObjective+80,
                "client did not reach playable mission");
        if (skip) Require(!cinematics && firstDialogue==mission.skipDialogue &&
                          firstObjective==mission.skipObjective && active==mission.skipActive,
                          "skipped opening order");
        if (!skip && mission.id==std::string("SC2_CA_U01"))
            Require(cinematics && firstDialogue==95 && active==531 && firstObjective==531,"UEF opening order");
        Require(!host.movie.Active(),"unfinished movie");
        VerifyCommander(sim,view,mission);
        if (tutorial) {
            Require(host.dialog.IsOpen() && meshes.Size()==12,"tutorial marker group");
            auto* panel=host.dialog.Current();
            auto* text=panel?panel->Find("t_dialog"):nullptr;
            Require(text && !text->style.text.empty(),"tutorial dialog string");
            Script(L,"playerSync.clearMarkers()");
            Require(!meshes.Size(),"tutorial mesh cleanup");
        }
        const auto& objectives=view.objectives.items;
        Require(!objectives.empty() && objectives.front()->type=="primary" &&
                objectives.front()->title.find(mission.objective)==0,
                "missing primary objective");
        std::printf("objective %s %s\n",objectives.front()->tag.c_str(),objectives.front()->title.c_str());
        auto* icon=objectivesView.Find("b_obj_icon_1");
        auto* popup=objectivesView.Find("g_objective_popup");
        auto* close=objectivesView.Find("btn_close");
        auto* name=objectivesView.Find("label_objective_name");
        auto* progress=objectivesView.Find("label_objective_status");
        Require(icon && popup && !popup->visible && name && progress && close,"initial objective controls");
        auto r=icon->rect;
        Require(objectivesView.At((r.x0+r.x1)/2,(r.y0+r.y1)/2)==icon,"campaign objective hit");
        objectivesView.Tick(icon,.1f);
        Require(objectivesView.Click(*icon,false) && popup->visible,"campaign objective detail");
        auto caption=name->style.text;
        Require(caption.find("Primary - ")==0 && caption.size()>10 &&
                caption.find("<LOC ")==std::string::npos,"campaign objective title");
        Require(progress->style.text==objectives.front()->progress,"campaign objective progress");
        Require(objectivesView.Click(*close,false) && !popup->visible,"campaign objective close");
        Require(objectivesView.Error().empty() && !lua_gettop(L),"campaign HUD resources");
        std::printf("mission panel %s progress %s\n",caption.c_str(),progress->style.text.c_str());
        std::printf("transmissions %d voices %d visible %d captions %d preload %d evict %d\n",
                    transmissions,voices,visible,lines,requests,evictions);
        Require(transmissions && voices && visible && lines && evictions && pip.Error().empty(),
                "campaign transmission handler");
        Script(L,R"lua(
            assert(import('/lua/ui/campaign/campaignmanager.lua').campaignMode,"not campaign")
            assert(playerSync.active==true,"game screen still hidden")
        )lua");
        Script(sim.mLua,R"lua(
            assert(UIGetTransitionToGame())
            assert(ScenarioInfo.PartNumber==1,"not in first operation")
            assert(ScenarioInfo.PLAYER_CDR and not ScenarioInfo.PLAYER_CDR:IsDead(),"missing commander")
            assert(ScenarioInfo.DialogueFinished and ScenarioInfo.DialogueFinished['DIALOG_ID_1'],"dialogue completion missing")
        )lua");
    }
    boot.DestroySession();
    Require(!errors.count,"campaign shutdown");
}
} // namespace

int main(int argc,char** argv) {
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const Mission& mission=Lookup(argv[2]);
        const std::string mode=argv[3];
        Require(mode=="skip" || mode=="intro","expected a campaign intro mode");
        Require(mode!="skip" || mission.skipActive,"tutorial requires the opening");
        auto menu=mode=="skip" && std::string(mission.id)=="SC2_CA_U01"?CheckCatalog:nullptr;
        int result=RunHosted(argv[1],mission,mode=="skip",0,menu,
            [&](LaunchHost& host,SessionLaunch& launch,RRuleGameRulesImpl& rules,CDiskWatchHost& watch) {
                Play(host,launch,rules,watch,mission,mode=="skip");
            });
        if (!result) std::printf("stockcampaign passed %s %s\n",mission.id,mode.c_str());
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stockcampaign: %s\n",e.what());
        return 1;
    }
}
