#include "stock_campaign_launch.h"
#include "stock_campaign_user.h"
#include "stock_campaign_opening.h"
#include "stock_campaign_wave.h"
#include "../src/moho/WorldCursorLua.h"
#include "stock_save_session.h"
#include "stock_objective.h"
#include "../src/moho/SimEconomy.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace {
using namespace Moho;
using namespace stockcampaign;
using stockskirmish::Script;

unsigned VerifyCommander(Sim& sim,const stockworld::Session& view,const Mission& mission) {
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
    Script(view.L,("assert(GetUnitById('"+std::to_string(id.value)+"'):GetArmy()==GetFocusArmy())").c_str());
    return id.value;
}

// Expected army counts come from each _scenario.lua. The primary title
// keys come from the matching M1_obj10_NAME in _OpStrings.lua.
const Mission& Operation(const std::string& id) {
    static constexpr Mission ops[]{
        {"SC2_CA_U01","UEF","uul0001","<LOC SCENARIO_0413>",4,0,0,0,0,0,0},
        {"SC2_CA_U02","UEF","uul0001","<LOC SCENARIO_0426>",3,0,0,0,0,0,0},
        {"SC2_CA_U03","UEF","uul0001","<LOC SCENARIO_0441>",2,0,0,0,0,0,0},
        {"SC2_CA_U04","UEF","uul0001","<LOC SCENARIO_0456>",5,0,0,0,0,0,0},
        {"SC2_CA_U05","UEF","uul0001","<LOC SCENARIO_0471>",3,0,0,0,0,0,0},
        {"SC2_CA_U06","UEF","uul0001","<LOC SCENARIO_0484>",4,0,0,0,0,0,0},
        {"SC2_CA_I01","Illuminate","uil0001","<LOC SCENARIO_0227>",4,0,0,0,0,0,0},
        {"SC2_CA_I02","Illuminate","uil0001","<LOC SCENARIO_0238>",3,0,0,0,0,0,0},
        {"SC2_CA_I03","Illuminate","uil0001","<LOC SCENARIO_0251>",4,0,0,0,0,0,0},
        {"SC2_CA_I04","Illuminate","uil0001","<LOC SCENARIO_0268>",4,0,0,0,0,0,0},
        {"SC2_CA_I05","Illuminate","uil0001","<LOC SCENARIO_0277>",4,0,0,0,0,0,0},
        {"SC2_CA_I06","Illuminate","uil0001","<LOC SCENARIO_0290>",6,0,0,0,0,0,0},
        {"SC2_CA_C01","Cybran","ucl0001","<LOC SCENARIO_0155>",3,0,0,0,0,0,0},
        {"SC2_CA_C02","Cybran","ucl0001","<LOC SCENARIO_0168>",3,0,0,0,0,0,0},
        {"SC2_CA_C03","Cybran","ucl0001","<LOC SCENARIO_0179>",6,0,0,0,0,0,0},
        {"SC2_CA_C04","Cybran","ucl0001","<LOC SCENARIO_0192>",4,0,0,0,0,0,0},
        {"SC2_CA_C05","Cybran","ucl0001","<LOC SCENARIO_0203>",2,0,0,0,0,0,0},
        {"SC2_CA_C06","Cybran","ucl0001","<LOC SCENARIO_0214>",3,0,0,0,0,0,0},
    };
    for (const auto& op:ops) if (id==op.id) return op;
    throw std::runtime_error("unknown campaign operation");
}

// Capture simulation objects directly. The currently focused player
// cannot see every army and its visible records include interpolated poses.
struct UnitState {
    std::string blueprint;
    std::array<float,3> position;
    float health,maxHealth;
    unsigned parent;
    bool building,dead;
};

struct Sample {
    int tick=0;
    unsigned commander=0;
    std::array<float,3> position{};
    std::map<unsigned,UnitState> units;
    std::vector<std::string> objectives;
};

// SC2_CA_I02 counts specific attackers from thirteen platoons. Capture the
// script's list before combat so a unit removed during load still has an ID.
// A steering restart can change the order of kills. Check the live objective
// against the actual losses on each timeline, including both reloads.
struct Landing {
    std::map<unsigned,int> lossTick;
    int completion=0;

    void Identify(Sim& sim) {
        auto* L=sim.mLua;
        const char* query=R"lua(
            local list={}
            for _,u in ScenarioInfo.P1_ObjectiveUnits do
                table.insert(list,u:GetEntityId())
            end
            return list
        )lua";
        Require(!gpg::LoadLuaChunk(L,query,"@landing") && !lua_pcall(L,0,1,0) &&
                lua_istable(L,-1) && lua_objlen(L,-1)==45,"landing target list");
        for (int i=1;i<=45;++i) {
            lua_rawgeti(L,-1,i);
            auto id=unsigned(lua_tointeger(L,-1));
            lua_pop(L,1);
            Require(sim.mEntities->Find({id}) && lossTick.emplace(id,0).second,"landing target identity");
        }
        lua_pop(L,1);
    }

    void Check(Sim& sim,stockworld::Session& view) {
        unsigned losses=0;
        for (auto& [id,tick]:lossTick) {
            auto* entity=sim.mEntities->Find({id});
            if (!entity || entity->mVariable.mUnknown115) {
                if (!tick) tick=sim.mTick;
                ++losses;
            } else Require(!tick,"landing target returned after death");
        }
        Require(!view.objectives.items.empty(),"missing landing objective");
        auto& goal=*view.objectives.items.front();
        Require(goal.progress=="("+std::to_string(losses)+"/45)" &&
                goal.complete==(losses==45?"complete":"incomplete"),"landing progress disagrees with losses");
        if (losses==45 && !completion) completion=sim.mTick;
    }
};

struct Comparison {
    Landing marked,reloaded;
    Sample before,after,resumed;
    bool repeat=false;
};

Sample Observe(const char* phase,const Mission& mission,Sim& sim,stockworld::Session& view) {
    Require(view.receiver.tick==sim.mTick && !sim.mStopped,"unpublished campaign frame");
    Sample sample;
    sample.tick=sim.mTick;
    sample.commander=VerifyCommander(sim,view,mission);
    auto p=stockskirmish::Actor(sim,sample.commander).GetPosition();
    sample.position={p.x,p.y,p.z};
    for (auto& entry:sim.mEntities->Units()) {
        auto& unit=stockskirmish::Actor(sim,entry.first);
        const auto point=unit.GetPosition();
        const auto& data=unit.mVariable;
        auto* parent=unit.mParent.Get();
        sample.units.emplace(entry.first,UnitState{unit.GetUnitBlueprint()->mBlueprintId.c_str(),
            {point.x,point.y,point.z},data.mUnknown1C[0],data.mUnknown1C[1],
            parent?parent->mConstant.mEntity.value:0xf0000000u,bool(data.mUnknown114),bool(data.mUnknown115)});
    }
    std::printf("%s tick %d units %zu commander %u position %.5f %.5f %.5f objectives %zu\n",
                phase,sim.mTick,sample.units.size(),sample.commander,p.x,p.y,p.z,view.objectives.items.size());
    for (auto& item:view.objectives.items) {
        std::string value=item->tag+" "+item->type+" "+item->title+" "+item->progress+" "+item->complete;
        sample.objectives.push_back(value);
        std::printf("objective %s\n",value.c_str());
    }
    std::sort(sample.objectives.begin(),sample.objectives.end());
    Require(!sample.objectives.empty(),"missing campaign objectives");
    return sample;
}

bool Matches(const char* comparison,const Sample& a,const Sample& b) {
    Require(a.tick==b.tick && a.commander==b.commander,"campaign timing or commander identity");
    unsigned shared=0,changed=0,moved=0,damaged=0,flags=0;
    for (const auto& [id,before]:a.units) {
        auto it=b.units.find(id);
        if (it==b.units.end()) continue;
        ++shared;
        const auto& after=it->second;
        changed+=before.blueprint!=after.blueprint;
        moved+=before.position!=after.position;
        damaged+=before.health!=after.health || before.maxHealth!=after.maxHealth;
        flags+=before.parent!=after.parent || before.dead!=after.dead || before.building!=after.building;
    }
    auto missing=a.units.size()-shared;
    auto extra=b.units.size()-shared;
    std::printf("compare %s tick %d shared %u missing %zu extra %zu blueprint %u position %u health %u state %u objectives %d\n",
                comparison,a.tick,shared,missing,extra,changed,moved,damaged,flags,int(a.objectives!=b.objectives));
    return !missing && !extra && !changed && !moved && !damaged && !flags &&
           a.position==b.position && a.objectives==b.objectives;
}

int PanelSlot(stockworld::Session& view,const Mission& mission) {
    int n=0;
    for (auto& item:view.objectives.items) {
        if (item->complete=="complete") continue;
        ++n;
        if (item->type=="primary" && item->title.find(mission.objective)==0) return n;
    }
    return 0;
}

void OpenPrimary(ui::ObjectiveView& panel,stockworld::Session& view,const Mission& mission) {
    auto n=PanelSlot(view,mission);
    Require(n>0 && n<=4,"primary objective missing from HUD");
    auto* icon=panel.Find(("b_obj_icon_"+std::to_string(n)).c_str());
    auto* popup=panel.Find("g_objective_popup");
    auto* close=panel.Find("btn_close");
    auto* name=panel.Find("label_objective_name");
    auto* progress=panel.Find("label_objective_status");
    Require(icon && popup && !popup->visible && name && progress && close,"objective popup controls");
    auto r=icon->rect;
    Require(panel.At((r.x0+r.x1)/2,(r.y0+r.y1)/2)==icon,"primary objective hit test");
    panel.Tick(icon,.1f);
    Require(panel.Click(*icon,false) && popup->visible,"open primary objective");
    for (auto& item:view.objectives.items) if (item->title.find(mission.objective)==0) {
        auto localized=LOC(view.L,item->title.c_str());
        Require(!localized.empty() && name->style.text.find(localized)!=std::string::npos &&
                name->style.text.find("<LOC ")==std::string::npos,"primary title localization");
        Require(progress->style.text==item->progress,"primary progress value");
    }
    std::printf("panel %s progress %s\n",name->style.text.c_str(),progress->style.text.c_str());
    Require(panel.Click(*close,false) && !popup->visible && panel.Error().empty() && !lua_gettop(view.L),
            "close primary objective");
}

struct Observer {
    const char* flag;
    const char* level;
    const char* file;
    const char* name;
    int endTick;
};

constexpr Observer observers[]={
    {"--outpost","SC2_CA_U02","campaign_triggers.lua","outpost",1300},
    {"--takeover","SC2_CA_U04","campaign_triggers.lua","takeover",1050},
    {"--silos","SC2_CA_U05","campaign_triggers.lua","silos",8100},
    {"--relays","SC2_CA_U06","campaign_triggers.lua","relays",1950},
    {"--blockade","SC2_CA_I01","campaign_triggers.lua","blockade",1093},
    {"--kraken","SC2_CA_U03","kraken.lua","Kraken",121},
    {"--landing","SC2_CA_I02","landing.lua","landing",0}, // 75 ticks after the last death
    {"--colossus","SC2_CA_I02","colossus.lua","Colossus",1670},
    {"--teleport","SC2_CA_I03","teleport.lua","teleport",778},
    {"--cannon","SC2_CA_I04","cannon.lua","cannon",1008},
    {"--temple","SC2_CA_I05","temple.lua","temple",735},
    {"--maddox","SC2_CA_I06","maddox.lua","maddox",920},
    {"--brain","SC2_CA_C01","brain.lua","brain",2805},
    {"--rogue","SC2_CA_C02","rogue.lua","rogue",620},
    {"--station","SC2_CA_C03","station.lua","station",577},
    {"--soul","SC2_CA_C04","soul.lua","soul",533},
    {"--carrier","SC2_CA_C05","carrier.lua","carrier",850},
    {"--coil","SC2_CA_C06","coil.lua","coil",2300},
};

void Exercise(LaunchHost& host,const Mission& mission,Sim& sim,freshproduction::LocalClient& client,
              stocksave::Session& slot,Comparison& saved,bool intro,WaveTrial* wave=nullptr,bool checkpoint=false,
              const Observer* observer=nullptr,int selectedDifficulty=2) {
    const bool restored=slot.Loaded();
    const auto& game=slot.Manager().mGame;
    const std::string id=mission.id;
    int difficulty=game.mUnknown158,skip=int(game.mUnknown15C);
    if (slot.ScriptCampaign()) {
        Require(checkpoint && restored && slot.Operation()==id,"scripted campaign checkpoint");
        auto* L=sim.mLua;
        lua_getglobal(L,"ScenarioInfo");
        lua_getfield(L,-1,"Options");
        lua_getfield(L,-1,"Difficulty");
        lua_getfield(L,-2,"NoNIS");
        difficulty=int(lua_tointeger(L,-2));
        skip=lua_toboolean(L,-1);
        lua_pop(L,4);
    } else {
        Require(slot.Campaign() && game.mUnknown48==id &&
                game.mUnknown64=="/maps/"+id+"/"+id+"_scenario.lua","mission metadata");
    }
    Require(difficulty==selectedDifficulty && bool(skip)==!intro,"campaign difficulty and cinematic settings");
    Require(sim.mArmies.size()==mission.armies,"campaign armies");
    CheckCampaignRules(mission.id,slot.Original(),*sim.mRules,sim.mLua);
    std::printf("%s %s tick %d armies %zu difficulty %d skip %d\n",restored?"loaded":"new",
                id.c_str(),sim.mTick,sim.mArmies.size(),difficulty,skip);
    stockworld::Session view(sim,client,&host.prefs);
    CTaskStage tasks;
    CampaignUnits units(view);
    UIWorldMeshBindings meshes(view.groups);
    meshes.context.rules=sim.mRules;
    stockobjective::Assets sheets;
    ui::ScenePainter painter(sheets);
    std::unique_ptr<ui::ObjectiveView> panel;
    std::unique_ptr<Opening> opening;
    if (intro && !restored) opening=std::make_unique<Opening>(view);
    int ready=0,first=0,active=0,foreign=0;
    stockworld::Session::Mission setup;
    setup.initialize=[&] {
        if (opening) opening->Configure(host,tasks);
        else ConfigurePlayer(host,view,tasks);
        units.Bind(true);
        if (!painter.Initialize(view.L)) throw std::runtime_error(painter.Error());
        panel=std::make_unique<ui::ObjectiveView>(view.L,view.objectives,painter);
        if (!panel->Load(1366,768,nullptr,nullptr)) throw std::runtime_error(panel->Error());
        if (opening) opening->Load(painter);
    };
    setup.tick=[&] {
        if (auto request=units.TakeForeignSelectionError()) {
            auto& pod=stockskirmish::Actor(sim,request->value);
            Require(!restored && id=="SC2_CA_C06" && !view.driver.mSelection.Contains(request->value),
                    "unexpected foreign selection");
            if (!foreign) {
                Require(!active && pod.GetUnitBlueprint()->mBlueprintId=="uim0001" &&
                        view.orders.Selected().empty(),"opening escape pod");
            } else {
                Require(observer && std::string(observer->name)=="coil" && foreign==1 && active &&
                        pod.GetUnitBlueprint()->mBlueprintId=="ucm0001","victory escape pod");
                Script(sim.mLua,"assert(ScenarioInfo.VictoryStarted and ScenarioInfo.S1_obj10.Complete)");
            }
            ++foreign;
            std::printf("unavailable enemy escape pod %u tick %d\n",request->value,sim.mTick);
        }
        Require(!lua_gettop(view.L),"campaign user script error");
        tasks.Tick();
        if (host.screen.enabled && host.screen.ready && !host.screen.completed) {
            Require(!restored && !ready,"repeated loading screen");
            host.Click(*host.screen.panel,"PlayerReady");
            Require(host.screen.completed,"continue prompt ignored");
            ready=sim.mTick;
            host.screen.Shutdown();
        }
        if (!restored && !active) {
            lua_getglobal(view.L,"playerSync");
            lua_getfield(view.L,-1,"inactive");
            if (lua_isboolean(view.L,-1) && !lua_toboolean(view.L,-1)) active=sim.mTick;
            lua_pop(view.L,2);
        }
        if (!first && PanelSlot(view,mission)) first=sim.mTick;
        panel->Tick(nullptr,.1f,!active && !restored);
        if (opening) opening->Tick();
        host.movie.Update();
    };
    setup.commander=[]() -> UserUnit* { return nullptr; };
    view.Prepare("",{},&setup);
    CheckCampaignResearch(sim.mLua,view.L);
    // The rendered player attaches this cursor when its viewport is ready.
    // UseGamepad in gamemain.lua reads the current platform from the cursor.
    std::unique_ptr<WorldCursorLua> cursor;
    if (intro || id=="SC2_CA_U06")
        cursor=std::make_unique<WorldCursorLua>(view.widget,view.input,view.world,view.services,
                                                view.cursorState,&view.orders);
    slot.Restore(view);
    // The separate I02 defense and reward checks use the Normal enemy roster.
    const bool landing=!intro && id=="SC2_CA_I02" && selectedDifficulty==2;
    const bool repeat=saved.repeat;
    if (landing && !restored) saved.marked.Identify(sim);
    Landing targets=saved.marked;
    auto advance=[&](int tick) {
        while (sim.mTick<tick) {
            auto before=sim.mTick;
            client.Advance();
            Require(sim.mTick==before+1 && !sim.mStopped && !lua_gettop(sim.mLua) && !lua_gettop(view.L),
                    "campaign tick");
            // Phase 2 can allocate new entities using IDs of destroyed targets.
            if (landing && saved.before.tick && !targets.completion) targets.Check(sim,view);
        }
    };
    if (observer) {
        if (id=="SC2_CA_C06") {
            Script(host.L,"FrontEndData=FrontEndData or {}");
            RegisterFrontEndData(view.L,host.L);
        }
        std::ifstream file(observer->file,std::ios::binary);
        std::string code{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
        Require(!code.empty(),"missing campaign probe");
        lua_pushcfunction(sim.mLua,[](lua_State* L)->int {
            std::puts(luaL_checkstring(L,1));
            return 0;
        });
        lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        Script(sim.mLua,code.c_str());
        lua_pushnil(sim.mLua);
        lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        if (landing) {
            advance(170);
            while (!targets.completion && sim.mTick<2100) {
                targets.Check(sim,view);
                if (!targets.completion) advance(sim.mTick+1);
            }
            Require(targets.completion,"landing battle timed out");
        }
        if (id=="SC2_CA_C06") {
            // The three movie completions arrive on the UI clock.
            while (sim.mTick<observer->endTick && !host.dialog.IsOpen()) advance(sim.mTick+1);
            auto* scene=host.dialog.Current();
            auto* notice=scene?scene->Find("t_dialog"):nullptr;
            Require(foreign==2 && host.dialog.IsOpen() && notice && !notice->style.text.empty(),
                    "missing C06 escape pod or result dialog");
        } else advance(observer->endTick?observer->endTick:targets.completion+75);
        return;
    }
    if (checkpoint) {
        Require(restored && !ready && sim.mTick>0 && first,"expected restored campaign objectives");
        const int start=sim.mTick;
        if (wave) wave->Begin(sim,view.L,host.L);
        else {
            std::ifstream file("team_restore.lua",std::ios::binary);
            std::string code{std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
            Require(!code.empty() && !file.bad(),"missing local save observer");
            lua_pushcfunction(sim.mLua,[](lua_State* L) -> int {
                std::puts(luaL_checkstring(L,1));
                return 0;
            });
            lua_setglobal(sim.mLua,"SC2_TEST_LOG");
            Script(sim.mLua,code.c_str());
            lua_pushnil(sim.mLua);
            lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        }
        std::map<std::string,std::string> previous;
        for (;;) {
            std::map<std::string,std::string> current;
            for (auto& item:view.objectives.items) {
                auto value=item->type+"|"+item->title+"|"+item->progress+"|"+item->complete;
                Require(current.emplace(item->tag,value).second,"duplicate objective");
                auto old=previous.find(item->tag);
                if (old==previous.end() || old->second!=value)
                    std::printf("SC2CP STATE %d %s|%s\n",sim.mTick,item->tag.c_str(),value.c_str());
            }
            for (const auto& row:previous) if (!current.count(row.first))
                std::printf("SC2CP REMOVED %d %s\n",sim.mTick,row.first.c_str());
            previous=std::move(current);
            if (sim.mTick==start+160) break;
            if (wave) wave->BeforeTick(view.L,sim.mTick+1);
            advance(sim.mTick+1);
        }
        if (wave) Require(wave->next==wave->schedule.size(),"unused checkpoint movie responses");
        advance(start+161);
        std::printf("SC2CP END %d\n",sim.mTick);
        return;
    }
    if (wave) {
        wave->Begin(sim,view.L,host.L);
        while (sim.mTick<10000 && !host.dialog.IsOpen()) {
            wave->BeforeTick(view.L,sim.mTick+1);
            advance(sim.mTick+1);
        }
        Require(ready && first && active && host.dialog.IsOpen(),"missing Prime Target result");
        Require(wave->next==wave->schedule.size(),"unused movie responses");
        auto* notice=host.dialog.Current()->Find("t_dialog");
        Require(notice && !notice->style.text.empty(),"empty result dialog");
        std::printf("Wave dialog %d %s\n",sim.mTick,notice->style.text.c_str());
        Script(view.L,R"lua(
            local briefing=assert(GetFrontEndData("NextOpBriefing"))
            assert(briefing.campaignID=="UEF" and briefing.opID=="SC2_CA_U02" and briefing.difficulty==2)
        )lua");
        std::puts("Wave briefing UEF SC2_CA_U02 2");
        return;
    }
    if (!restored) {
        if (!opening) advance(170);
        const int limit=opening?2100:600;
        while (sim.mTick<limit && (!ready || !first || !active)) advance(sim.mTick+1);
        std::printf("startup ready %d objective %d active %d\n",ready,first,active);
        if (!first) for (auto& item:view.objectives.items)
            std::printf("available %s %s %s\n",item->tag.c_str(),item->type.c_str(),item->title.c_str());
        Require(ready>0 && first>=ready && active>=ready,"first playable objective");
        Require(foreign==int(id=="SC2_CA_C06"),"missing enemy escape pod selection");
        if (opening) {
            advance(std::max(first,active)+80);
            const int deadline=sim.mTick+600;
            while (sim.mTick<deadline && opening->Pending()) advance(sim.mTick+1);
            opening->Verify(host,ready);
        } else advance(std::max(first,active)+30);
        Script(view.L,"assert(not playerSync.inactive and not playerSync.locked and not playerSync.nis)");
    } else {
        Require(!ready && sim.mTick==saved.before.tick && first,"restored publication");
    }
    Script(sim.mLua,intro?"assert(not ScenarioInfo.Options.NoNIS)":"assert(ScenarioInfo.Options.NoNIS)");
    Script(sim.mLua,R"lua(
        assert(ScenarioInfo.type=='campaign')
        assert(ScenarioInfo.PLAYER_CDR and not ScenarioInfo.PLAYER_CDR:IsDead())
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
    )lua");
    OpenPrimary(*panel,view,mission);
    auto selectCommander=[&](unsigned commander) {
        auto* target=view.receiver.FindUnit({commander});
        bool received=false;
        auto select=[&] {
            received=false;
            units.hudHost.selection=[&](const UserSelection& selected) {
                received=selected.size()==1 && selected.count(target);
            };
            Script(view.L,("SelectUnits({GetUnitById('"+std::to_string(commander)+"')})").c_str());
            units.hudHost.selection={};
            Require(received && view.driver.mSelection.Contains(commander),"campaign commander selection");
            advance(sim.mTick+5);
        };
        if (id=="SC2_CA_U06") {
            // SpecialPlayerSetup_Step2 installs an OnSelected trigger on the
            // player's ACU. Only the first selection in part one opens the tip.
            Script(sim.mLua,R"lua(
                assert(ScenarioInfo.PartNumber==1 and ScenarioInfo.OnSelectCallbacksAllowed)
                assert(not ScenarioInfo.OnSelect_CDR_Selected)
            )lua");
            select();
            Script(sim.mLua,"assert(ScenarioInfo.OnSelect_CDR_Selected)");
            auto* scene=host.dialog.Current();
            auto* text=scene?scene->Find("t_dialog"):nullptr;
            auto* L=sim.mLua;
            const char* expr="return import('/maps/SC2_CA_U06/SC2_CA_U06_OpStrings.lua').ONSELECT_CDR";
            Require(!gpg::LoadLuaChunk(L,expr,"@selection") && !lua_pcall(L,0,1,0) && lua_isstring(L,-1),
                    "missing U06 commander message");
            std::string label=lua_tostring(L,-1);
            lua_pop(L,1);
            Require(host.dialog.IsOpen() && text && !text->style.text.empty(),"missing U06 commander dialog");
            std::printf("commander dialog %s\n",text->style.text.c_str());
            Require(label.find("<LOC SCENARIO_0496>")==0 && text->style.text==LOC(view.L,label.c_str()),
                    "U06 commander message");
            auto* ok=scene->Find("b_1_1");
            Require(ok && ok->enabled && ok->visible,"U06 dialog OK button");
            // UIDialog dispatch returns false after processing the button.
            // Observe the actual scene state after releasing it.
            MauiEvent release;
            release.type=MET_ButtonRelease;
            release.keyCode=1;
            release.x=float((ok->rect.x0+ok->rect.x1)/2);
            release.y=float((ok->rect.y0+ok->rect.y1)/2);
            host.ui.ticks.Dispatch(*ok,release);
            Require(!host.dialog.IsOpen(),"U06 dialog did not close");
            Script(view.L,"SelectUnits({})");
            const bool controller=view.services.controller;
            view.services.controller=true;
            select();
            view.services.controller=controller;
            Require(!host.dialog.IsOpen(),"U06 dialog repeated");
        } else select();
    };
    if (opening) {
        selectCommander(VerifyCommander(sim,view,mission));
        std::printf("intro complete tick %d objectives %zu\n",sim.mTick,view.objectives.items.size());
        return;
    }
    Script(sim.mLua,("assert(ScenarioInfo.Options.Difficulty=="+std::to_string(selectedDifficulty)+")").c_str());
    if (!restored) {
        saved.before=Observe("save",mission,sim,view);
        if (!slot.Save("mission.sav",view)) throw std::runtime_error(slot.LastError());
        if (landing) targets.Check(sim,view);
        advance(saved.before.tick+70);
        saved.after=Observe("continuous",mission,sim,view);
    } else {
        Require(Matches("restore",saved.before,Observe("restore",mission,sim,view)),"checkpoint state changed");
        if (landing) {
            targets.Check(sim,view);
            Script(view.L,"assert(playerSync.sound=='SC2/SC2/Interface/snd_UI_Objective_Received')");
            Require(view.objectives.items.front()->startTime==sim.mTick/10,"restored objective start time");
        }
        advance(saved.after.tick);
        if (!saved.repeat) {
            saved.resumed=Observe("resumed",mission,sim,view);
            // Navigation agents rebuild their steering state at load. See
            // motionrestart for the paired measurements of the first beat.
            // Compare any differing continuation to an independent reload.
            saved.repeat=!Matches("continuation",saved.after,saved.resumed);
        } else {
            Require(Matches("repeat",saved.resumed,Observe("repeated",mission,sim,view)),
                    "the same checkpoint produced different continuations");
        }
    }
    if (landing) {
        while (!targets.completion && sim.mTick<2400 && !host.dialog.IsOpen()) advance(sim.mTick+1);
        Require(targets.completion,"landing objective timed out");
        if (repeat) Require(saved.reloaded.lossTick==targets.lossTick,"landing losses changed on repeated load");
        else if (restored) saved.reloaded=targets;
        std::printf("landing %s 45/45 tick %d\n",repeat?"repeated":restored?"resumed":"continuous",
                    targets.completion);

        // The last destruction starts the four-second timer in I02. Its
        // nested reward thread first runs in the same scheduler pass as
        // P2_Setup. Measure from this run's last loss, including after load.
        const auto done=targets.completion;
        Script(view.L,"assert(playerSync.sound=='SC2/SC2/Interface/snd_UI_Objective_Complete')");
        advance(done+39);
        Script(sim.mLua,"assert(ScenarioInfo.PartNumber==1)");
        advance(done+40);
        Script(sim.mLua,R"lua(
            assert(ScenarioInfo.PartNumber==2 and ScenarioInfo.P2_ENEM01_Experimental_Factory)
            assert(ScenarioInfo.AssaultBlock and table.getn(ScenarioInfo.P2_ObjectiveUnits)==6)
        )lua");
        advance(done+68);
        Script(view.L,"assert(playerSync.sound~='SC2/SC2/Interface/snd_UI_Award_research')");
        advance(done+69);
        Script(view.L,R"lua(
            assert(playerSync.sound=='SC2/SC2/Interface/snd_UI_Award_research')
            assert(playerSync.text.text=='Research Reward: 5 Points!')
        )lua");
        auto* economy=sim.mArmies.front()->GetEconomy();
        Require(economy,"missing player economy");
        for (int offset=71;offset<=74;++offset) {
            advance(done+offset);
            const auto& total=economy->mTotals;
            std::printf("grant %d tick %d queued %.9g stored %.9g income %.9g\n",
                        offset,sim.mTick,economy->mGiven.mResearch,total.mValues[0].mResearch,
                        total.mValues[1].mResearch);
        }
    }
    if (id=="SC2_CA_U06") selectCommander(saved.before.commander);
}

void Mount(const char* data) {
    auto fs=DISK_CreateFileSystem({},".");
    for (auto* key:{"bp.scd","lua.old","loc_US.scd"}) fs->AddSearchPath(key,"/",false);
    for (auto* key:{"ui.scd","fonts.scd","maps.scd"})
        fs->AddSearchPath((std::string(data)+"/"+key).c_str(),"/",false);
    DISK_SetFileSystem(std::move(fs));
}
}

int main(int argc,char** argv) {
    const bool savedIntro=(argc==5 || argc==6) && std::string(argv[3])=="--checkpoint-intro";
    const bool intro=savedIntro || (argc==4 && std::string(argv[3])=="--intro");
    const bool wave=argc==6 && std::string(argv[3])=="--wave" && std::string(argv[2])=="SC2_CA_U01";
    int difficulty=2;
    const bool specified=argc==5 && std::string(argv[3])=="--difficulty";
    if (specified) {
        const std::string value=argv[4];
        if (value!="1" && value!="2" && value!="3") return 2;
        difficulty=value.front()-'0';
    }
    const bool checkpoint=savedIntro || ((argc==5 || argc==6) && std::string(argv[3])=="--checkpoint");
    const Observer* observer=nullptr;
    if (argc==4) for (const auto& entry:observers)
        if (std::string(argv[3])==entry.flag && std::string(argv[2])==entry.level) observer=&entry;
    if (argc!=3 && !intro && !wave && !checkpoint && !observer && !specified) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const auto& mission=Operation(argv[2]);
        UserUnit::RegisterReflection();
        Mount(argv[1]);
        LaunchHost host;
        std::unique_ptr<OpeningQueries> cameraQueries;
        if (intro) cameraQueries=std::make_unique<OpeningQueries>(host.groups.sim);
        auto pending=host.Start(mission,!intro,unsigned(std::string(mission.id).back()-'1'),nullptr,difficulty);
        Comparison saved;
        WaveTrial trial;
        const bool replies=checkpoint && argc==6;
        if (wave) trial.Read(argv[4],argv[5]);
        if (replies) trial.Read("team_restore.lua",argv[5],true);
        pending->mInfo->AsNew()->mRandomSeed=wave?1234:73531;
        stockskirmish::Loading loading;
        loading.groups=&host.groups;
        loading.mountMission=[&] {
            for (auto* key:{"projectiles.scd","effects.scd"})
                DISK_GetFileSystem()->AddSearchPath((std::string(argv[1])+"/"+key).c_str(),"/",false);
        };
        auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
            Exercise(host,mission,sim,client,slot,saved,intro,(wave || replies)?&trial:nullptr,checkpoint,observer,difficulty);
        };
        if (checkpoint) {
            pending.reset();
            return stocksave::Run(true,play,argv[1],nullptr,nullptr,argv[4],nullptr,{},nullptr,loading);
        }
        if (stocksave::Run(true,play,argv[1],nullptr,nullptr,nullptr,nullptr,{},pending.get(),loading)) return 1;
        if (observer) {
            std::printf("stockmissions %s passed\n",observer->name);
            return 0;
        }
        if (wave) {
            std::puts("stockmissions wave passed");
            return 0;
        }
        if (intro) {
            std::puts("stockmissions intro passed");
            return 0;
        }
        pending.reset();
        auto resume=[&] {
            return stocksave::Run(true,play,argv[1],nullptr,nullptr,"mission.sav",nullptr,{},nullptr,loading);
        };
        if (resume()) return 1;
        if (saved.repeat && resume()) return 1;
        std::puts(saved.repeat?"continuation differs, repeated load matched":"continuation matched");
        std::puts("stockmissions passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockmissions: %s\n",error.what());
        return 1;
    }
}