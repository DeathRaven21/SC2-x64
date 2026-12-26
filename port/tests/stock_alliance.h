#pragma once
#include "stock_campaign_orders.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/UserLuaConsole.h"
#include <cstdio>
#include <set>

namespace stockalliance {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using stockcampaign::Read;
inline constexpr stockcampaign::Mission level{
    "SC2_CA_U06","UEF","uul0001","<LOC SCENARIO_0484>",4,38,1177,1,0,0,0
};

struct Operation : stockcampaign::CampaignOrders {
    explicit Operation(stocktutorial::Orders& controls):CampaignOrders{controls,"alliance"} {}
    bool Goal(const char* title,const char* status,const char* progress=nullptr) const {
        for (const auto& item:view.objectives.items)
            if (item && item->title.find(title)==0)
                return item->complete==status && (!progress || item->progress==progress);
        return false;
    }
    void State() {
        auto str=Read(S,R"lua(
            local i=ScenarioInfo
            local function hp(v)
                if not v or v:IsDead() then return -1 end
                return math.floor(v:GetHealth())
            end
            return string.format('part %d cdr %d mass %d research %.2f west %d center %d east %d core %d',
                i.PartNumber,hp(i.PLAYER_CDR),ArmyBrains[1]:GetEconomyStored('MASS'),ArmyBrains[1]:GetEconomyStored('RESEARCH'),
                hp(i.P2_ReactorSwitch_West),hp(i.P2_ReactorSwitch_Central),hp(i.P2_ReactorSwitch_East),hp(i.P2_ReactorStructure))
        )lua");
        std::printf("alliance tick %d %s fighters %d AC-1000s %d\n",view.sim.mTick,str.c_str(),Ready("uua0101"),Ready("uux0102"));
    }
    void Opening(stockcampaign::LaunchHost& host,const stocktutorial::Click& click) {
        MauiEvent mouse;
        mouse.type=MET_MouseEnter;
        mouse.x=640;
        mouse.y=360;
        actions.viewport.HandleEvent(mouse);
        actions.Wait(12);
        State();
        Require(Goal("<LOC SCENARIO_0484>","incomplete","(0/1)"),"Panic Attack assignment");
        auto bounds=actions.Camera().playable;
        auto p=actions.commander.mPosition;
        Require(bounds.x0==88 && bounds.y0==216 && bounds.x1==724 && bounds.y1==928 &&
                std::abs(p.x-212)<.1f && std::abs(p.z-844.5f)<.1f,"alliance convoy start");
        Require(Ready("uul0101")==12 && Ready("uul0103")==16 && Ready("uul0105")==6 &&
                Ready("uub0001")==0 && Ready("uub0002")==0,"alliance opening forces");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.PartNumber==1 and i.OnSelectCallbacksAllowed and not i.OnSelect_CDR_Selected)
            assert(i.M1_obj10.Active and not i.ALLY_CDR:IsDead())
            local a=ArmyBrains[1]
            assert(a:GetEconomyStored('MASS')==0 and a:GetEconomyStored('ENERGY')==0 and a:GetEconomyStored('RESEARCH')==0)
        )lua");
        actions.Select(actions.commander);
        for (int i=0;i<40 && !host.dialog.IsOpen();++i) actions.step();
        Script(S,"assert(ScenarioInfo.OnSelect_CDR_Selected)");
        auto* scene=host.dialog.Current();
        auto* text=scene?scene->Find("t_dialog"):nullptr;
        auto tip=Read(S,"return import('/maps/SC2_CA_U06/SC2_CA_U06_OpStrings.lua').ONSELECT_CDR");
        Require(host.dialog.IsOpen() && text && tip.find("<LOC SCENARIO_0496>")==0 &&
                text->style.text==LOC(view.L,tip.c_str()),"alliance commander message");
        std::printf("alliance commander dialog %s tick %d\n",text->style.text.c_str(),view.sim.mTick);
        click(*scene,"b_1_1");
        Require(!host.dialog.IsOpen(),"alliance commander tip dismissal");
        State();
        Require(view.driver.mSelection.Contains(actions.commander.mId.value),"alliance selected commander");
        actions.Wheel(-4);
        // The mission gives the player the surviving allied base. Which
        // structures survive the relief fight depends on the engagement.
        Script(S,R"lua(
            local framework=import('/lua/sim/ScenarioFramework.lua')
            local give=framework.GiveUnitToArmy
            local watched={uub0001=0,uub0002=0,uub0801=0,uub0702=0,uub0701=0}
            baseTransfer={counts=watched,restore=function() framework.GiveUnitToArmy=give end}
            function framework.GiveUnitToArmy(unit,army)
                if not unit or unit:IsDead() or army~=ScenarioInfo.ARMY_PLAYER or
                        unit:GetArmy()~=ScenarioInfo.ARMY_ALLY01 then
                    return give(unit,army)
                end
                local id=unit:GetBlueprint().BlueprintId
                local built=watched[id] and unit:GetFractionComplete()==1
                local moved=give(unit,army)
                if built then
                    assert(moved and not moved:IsDead() and moved:GetArmy()==army)
                    assert(moved:GetBlueprint().BlueprintId==id and moved:GetFractionComplete()==1)
                    watched[id]=watched[id]+1
                end
                return moved
            end
        )lua");
        MoveSelected("uul0001",438,548);
        Deploy("uul0101",434,556);
        Deploy("uul0103",429,562);
        Deploy("uul0105",426,568);
        for (int i=0;i<285 && !Goal("<LOC SCENARIO_0486>","incomplete") && Ready("uul0001");++i) {
            actions.Wait(20);
        }
        State();
        Require(Goal("<LOC SCENARIO_0484>","complete","(1/1)") &&
                Goal("<LOC SCENARIO_0486>","incomplete","(0/3)"),"alliance Greer relief");
        for (int i=0;i<950 && !Goal("<LOC SCENARIO_0490>","incomplete");++i) actions.step();
        State();
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.PartNumber==2 and not i.OnSelectCallbacksAllowed and not i.P1_StreamAttacksAllowed)
            assert(i.M1_obj10.Complete and i.M2_obj10.Active and i.S1_obj10.Active)
            assert((not i.ALLY_CDR or i.ALLY_CDR:IsDead()) and not i.PLAYER_CDR:IsDead())
            assert(table.getn(i.P2_ObjectiveSwitches)==3 and not i.P2_ReactorStructure:IsDead())
            assert(table.getn(i.AssignedObjectives)==3 and table.getn(i.KriptorList)==3)
        )lua");
        bounds=actions.Camera().playable;
        Require(bounds.x0==0 && bounds.y0==52 && bounds.x1==972 && bounds.y1==1020,
                "alliance expanded battlefield");
        Require(Goal("<LOC SCENARIO_0490>","incomplete","(0/1)") &&
                view.objectives.items.size()==3,"alliance research assignment");
        Script(S,"baseTransfer.restore()");
        for (auto id:{"uub0001","uub0002","uub0801","uub0702","uub0701"}) {
            int gifts=std::stoi(Read(S,std::string("return tostring(baseTransfer.counts.")+id+")"));
            std::printf("alliance base %s transferred %d ready %d\n",id,gifts,Ready(id));
            Require(gifts>0 && gifts==Ready(id),"alliance transferred base");
        }
        Script(S,"baseTransfer=nil");
        auto objective=Read(S,"return table.concat(ScenarioInfo.ResearchData.ObjectiveUnlock,',')");
        Require(objective=="UBU_NOAHUNITCANNON","alliance research technology");
        std::printf("alliance Greer rescued, Chain Reaction 0/3, technology %s tick %d\n",
                    objective.c_str(),view.sim.mTick);
    }
    using Page=ui::ConstructionTab;
    void SelectPage(Page tab) {
        production.Update();
        const unsigned index=tab==Page::Advanced?2:3;
        if (production.bar.SelectedTab()==index) return;
        auto* button=production.scene.Find(index==2?"rb_tab_2":"rb_tab_3");
        Require(button && button->visible && button->enabled && button->userData==int(tab),
                "alliance construction tab");
        auto& r=button->rect;
        auto hit=production.bar.Hit((r.x0+r.x1)/2,(r.y0+r.y1)/2);
        Require(hit.control==button && hit.kind==ui::ConstructionBar::Kind::ConstructionTabSelect &&
                ui::construction::Activate(production.bar,hit,view.orders,{})==ui::construction::Result::Changed &&
                production.bar.SelectedTab()==index,"alliance construction page");
    }
    // Another structure of the same type can fall while the commander builds.
    // Track the new ID instead of comparing two totals.
    UserUnit& Build(const char* id,float x,float z,Page tab=Page::Basic) {
        std::set<unsigned> previous;
        for (auto* unit:actions.Own(id)) previous.insert(unit->mId.value);
        Focus(actions.commander.mPosition);
        actions.Select(actions.commander);
        if (tab!=Page::Basic) SelectPage(tab);
        production.Place(actions.commander,id,{x,0,z});
        for (int i=0;i<180;++i) {
            actions.Wait(10);
            for (auto* unit:actions.Own(id)) if (!unit->mBeingBuilt && !previous.count(unit->mId.value)) {
                State();
                return *unit;
            }
        }
        State();
        throw std::runtime_error(std::string("alliance new structure ")+id);
    }
    void Gantry(float x,float z) {
        auto& field=Build("uub0012",x,z,Page::Experimental);
        Focus(field.mPosition);
        actions.Select(field);
        for (int j=0;j<8;++j) production.Queue(field,"uux0102");
        std::printf("alliance AC-1000 production tick %d\n",view.sim.mTick);
    }
    void Wing() {
        const char* id="uux0102";
        Require(Ready(id)>0,"alliance gunships remaining");
        for (int i=0;i<8 && actions.Camera().Distance()>450;++i) actions.Wheel(1);
        auto group=actions.Own(id);
        Focus(group.front()->mPosition);
        for (int i=0;i<9 && actions.Camera().Distance()<800;++i) actions.Wheel(-1);
        SelectGroup(id);
    }
    void Strike(const char* id,float z) {
        if (view.orders.Selected().size()<2) Wing();
        for (int i=0;i<8;++i) {
            // The reactor has a much larger footprint than its relays.
            float radius=i>=2 && std::string(id)=="scb1601"?38.f:3.f;
            if (AttackContact(id,-1,z-8,z+8,radius)) return;
            actions.Wait(8);
        }
        throw std::runtime_error(std::string("alliance unreachable ")+id);
    }
    // The scenario starts a delayed explosion at five percent health.
    // Turn away after observing that threshold in the player frame.
    bool Failing(float z) const {
        for (auto& entry:view.orders.entities) {
            auto* u=dynamic_cast<UserUnit*>(entry.second);
            if (!u || u->mDead || !u->mBlueprint || u->mBlueprint->mBlueprintId!="scb1602") continue;
            if (std::abs(u->mPosition.z-z)<8 && u->mMaxHealth>0 && u->mHealth<=u->mMaxHealth*.05f) return true;
        }
        return false;
    }
    bool Relay(int count,float z,float next,bool fired) {
        if (!fired) Strike("scb1602",z);
        auto progress="("+std::to_string(count)+"/3)";
        bool departing=false;
        const auto* status=count==3?"complete":"incomplete";
        for (int n=0;n<520;++n) {
            actions.Wait(4);
            if (Goal("<LOC SCENARIO_0486>",status,progress.c_str())) break;
            if (!departing && !view.orders.Selected().empty() && Failing(z)) {
                departing=true;
                std::printf("alliance leaving relay %d tick %d\n",count,view.sim.mTick);
                if (next) Strike("scb1602",next);
                else MoveSelected("uux0102",848,181);
            }
            if (n%85==0) {
                State();
                Require(Ready("uul0001")>0,"alliance commander alive");
                if (!departing && view.orders.Selected().size()<2 && Ready("uux0102")>=3) Strike("scb1602",z);
            }
        }
        State();
        Require(Goal("<LOC SCENARIO_0486>",status,progress.c_str()),"alliance relay progress");
        std::printf("alliance Chain Reaction %d/3 tick %d\n",count,view.sim.mTick);
        return departing;
    }
    // The player frame hides enemy ammunition. The assertion checks the
    // simulation before and after the player targets the marked relay.
    int Defense() const {
        auto stock=Read(S,R"lua(
            local a=ArmyBrains[ScenarioInfo.ARMY_ENEM01]
            for _,unit in a:GetListOfUnits(categories.uub0203,false,true) do
                local p=unit:GetPosition()
                if math.abs(p[1]-645)<1 and math.abs(p[3]-180)<1 and not unit:IsDead() then
                    return tostring(unit:GetAntiNukeSiloAmmoCount())
                end
            end
            return "-1"
        )lua");
        return std::stoi(stock);
    }
    void Command(const char* key) {
        ui::GameHud hud(production.resources);
        if (!hud.Load(view.L,1280,720) || !hud.Update(view.orders,view.receiver,false,0.f,.1f,&view.services))
            throw std::runtime_error(hud.Error());
        Require(hud.CommandsVisible(),"alliance HUD command scene");
        auto icon=std::string("pc_")+key+"_u.dds";
        for (int n=1;n<=8;++n) {
            auto* button=hud.Find(("orders_abil_0"+std::to_string(n)).c_str());
            if (!button || !button->visible) continue;
            std::printf("alliance command %s slot %d enabled %d\n",button->style.textures[0].c_str(),n,button->enabled);
            if (button->style.textures[0].find(icon)==std::string::npos) continue;
            auto& rect=button->rect;
            auto* hit=hud.At((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
            Require(hit==button && button->enabled,"alliance HUD command hit");
            for (auto& event:hit->events) for (auto& action:event.second) if (action.name=="CommandXtra") {
                Require(hud.HandleCommand(*hit,action,view.orders),"alliance HUD dispatch");
                return;
            }
        }
        throw std::runtime_error(std::string("alliance HUD command missing ")+key);
    }
    void MakeMissile() {
        Require(Ready("uub0107")==1,"alliance completed missile silo");
        auto* silo=actions.Own("uub0107").front();
        Focus(silo->mPosition);
        actions.Select(*silo);
        Command("SiloBuildNuke");
        auto* order=silo->mQueue->Last();
        Require(order && order->Type()==UNITCOMMAND_BuildSiloNuke,"alliance missile queue");
        std::printf("alliance SiloBuildNuke tick %d\n",view.sim.mTick);
    }
    void FireMissile(float x,float z) {
        auto* silo=actions.Own("uub0107").front();
        Focus(silo->mPosition);
        actions.Select(*silo);
        actions.Wheel(-4);
        auto pixel=actions.Aim({x,view.sim.mMap->SurfaceHeight(x,z),z});
        Command("Nuke");
        Target(pixel,RULEUCC_Nuke);
        auto* order=silo->mQueue->Last();
        Require(order && order->Type()==UNITCOMMAND_Nuke,"alliance launch queue");
        for (int i=0;i<500 && !Goal("<LOC SCENARIO_0492>","complete");++i) actions.step();
        State();
        Script(S,"assert(ScenarioInfo.P2_NukeObjectiveCompleted and ScenarioInfo.H1_obj10.Complete)");
        Require(Goal("<LOC SCENARIO_0492>","complete"),"alliance Nuke King");
        std::printf("alliance Nuke King tick %d\n",view.sim.mTick);
    }
    void Target(draw::Point2 pixel,ERuleBPUnitCommandCaps cap) {
        auto& viewport=actions.viewport;
        Require(GetUserCommandMode(view.L).name=="order" && Hover(pixel).valid,"alliance command mode");
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=1;
        mouse.modifiers=8;
        Require(viewport.HandleEvent(mouse) && viewport.input.primary.event.action==cap,"alliance target order");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        viewport.HandleEvent(mouse);
    }
    void Launch() {
        auto* field=actions.Own("uub0002").front();
        Focus(field->mPosition);
        actions.Select(*field);
        for (int i=0;i<20;++i) production.Queue(*field,"uua0101");
        Buy("UBB_BUILDCOST",1);
        Buy("UBB_BUILDTIME",2);
        Buy("UBB_INCREASEHEALTH",3);
        Buy("UBU_SHIELDGENERATOR",4);
        Buy("UBB_INTEL",2);
        Buy("UBU_FORTIFIEDARTILLERY",3);
        Buy("UBB_ARTILLERYRANGE",5);
        Build("uub0801",447,500);
        Build("uub0801",437,498);
        Build("uub0702",446,507);
        Build("uub0702",446,514);
        Build("uub0702",446,521);
        Build("uub0702",439,521);
        Build("uub0202",461,503,Page::Advanced);
        Buy("UBU_ICBMLAUNCHFACILITY",13);
        Build("uub0107",461,514,Page::Advanced);
        for (int n=0;n<140;++n) {
            if (Read(S,R"lua(
                local a=ArmyBrains[1]
                return a:GetEconomyStored('MASS')>=750 and a:GetEconomyStored('ENERGY')>=3000 and 'yes' or 'no'
            )lua")=="yes") break;
            actions.Wait(10);
        }
        MakeMissile();
        for (int n=0;n<325;++n) {
            actions.Wait(10);
            if (!Ready("uub0107")) break;
            auto& data=actions.Own("uub0107").front()->mUnitVariable;
            if (data.mUnknown3C[1][2]>0) break;
            if (n%40==0) {
                State();
                std::printf("alliance silo stock %d progress %.2f\n",int(data.mUnknown3C[1][2]),data.mUnknown2C[3]);
            }
        }
        Require(Ready("uub0107")==1 && actions.Own("uub0107").front()->mUnitVariable.mUnknown3C[1][2]>0,
                "alliance missile ready");
        Require(Defense()==5,"alliance stocked west missile defense");
        FireMissile(634,149);
        int before=0,after=0;
        for (int n=0;n<900 && !after;++n) {
            actions.step();
            int stock=Defense();
            if (stock==4 && !before) before=view.sim.mTick;
            if (stock==5 && before) after=view.sim.mTick;
        }
        Require(before && after>before && after-before<=332,"alliance defense missile and refill");
        Script(S,"assert(ScenarioInfo.P2_ReactorSwitch_West:GetHealth()==37000)");
        std::printf("alliance west silo 5 to 4 tick %d replenished tick %d\n",before,after);
    }
    void Loss(stocktutorial::Completion& completion,const stocktutorial::Click& click) {
        auto& host=completion.host;
        Deploy("uul0001",611,405);
        bool advanced=false;
        for (int n=0;n<13500 && !host.dialog.IsOpen();++n) {
            actions.step();
            for (auto* unit:actions.Own("uul0001")) if (unit->mPosition.x>520) advanced=true;
        }
        std::printf("alliance loss advance %d commander %d dialog %d tick %d\n",int(advanced),Ready("uul0001"),
                    int(host.dialog.IsOpen()),view.sim.mTick);
        Require(advanced && !Ready("uul0001") && host.dialog.IsOpen() && host.dialog.Current(),"alliance commander loss");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and not i.OpVictorious and i.PLAYER_CDR:IsDead())
        )lua");
        Script(view.L,R"lua(
            local x=playerSync.operation
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local y=progress.UEF.SC2_CA_U06
            assert(x and not x.success and x.opKey=='SC2_CA_U06' and x.difficulty==2)
            assert(not x.allPrimary and not y.success and not y.allPrimary)
            assert(not y[2].allPrimary and y[2].ScoreSummary)
            assert(not progress.Illuminate or not progress.Illuminate.SC2_CA_I01 or not progress.Illuminate.SC2_CA_I01.allPrimary)
        )lua");
        auto* text=host.dialog.Current()->Find("t_dialog");
        Require(text && text->style.text=="Operation failed","alliance loss dialog");
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=completion.results.summary;
        Require(summary.active && summary.scene && summary.operation=="SC2_CA_U06","alliance loss summary");
        auto* fail=summary.scene->Find("op_failed");
        auto* win=summary.scene->Find("op_completed");
        auto* next=summary.scene->Find("btn_nextop");
        std::string mission;
        Require(fail && fail->visible && win && !win->visible && next && !next->visible &&
                !summary.NextOperation(mission),"alliance loss indicators");
        std::string restart;
        for (auto* item:summary.scene->Layers()) {
            if (!item || !item->visible || !item->enabled) continue;
            for (const auto& event:item->events)
                for (const auto& action:event.second)
                    if (action.name=="RestartOp") restart=item->name;
        }
        Require(!restart.empty(),"alliance restart control");
        click(*summary.scene,restart.c_str());
        stockplay::SessionChange change;
        Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Restart,
                "alliance restart request");
        std::printf("alliance loss I01 unavailable restart %s tick %d\n",restart.c_str(),view.sim.mTick);
        completion.results.Shutdown();
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible && !catalog.completed.count("SC2_CA_I01"),"alliance locked next operation");
        auto* illuminate=catalog.menu->Find("campaign_illuminate");
        Require(illuminate && !illuminate->enabled,"alliance Illuminate locked after loss");
        catalog.Shutdown();
    }
    void Confirm(stocktutorial::Completion& completion,const stocktutorial::Click& click,bool bridge) {
        auto& host=completion.host;
        for (int i=0;i<2500 && !host.dialog.IsOpen();++i) actions.step();
        State();
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and i.OpVictorious)
            assert(i.M1_obj10.Complete and i.M2_obj10.Complete and i.M3_obj10.Complete and i.S1_obj10.Complete)
            assert(i.P2_ReactorStructure:IsDead() and i.P2_ReactorSwitch_West:IsDead() and
                   i.P2_ReactorSwitch_Central:IsDead() and i.P2_ReactorSwitch_East:IsDead())
        )lua");
        // U06 also awards the hidden objective when the reactor is
        // destroyed before any surviving King Kriptor crosses the bridge.
        const bool held=Read(S,R"lua(
            local i=ScenarioInfo
            if i.P2_FailedHiddenObj2 then
                assert(not i.KriptorsKilled and not i.H2_obj10)
                return 'no'
            end
            assert(i.KriptorsKilled and i.H2_obj10.Complete)
            return 'yes'
        )lua")=="yes";
        Require(!bridge || held,"alliance bridge protection");
        std::printf("alliance bridge award %d\n",int(held));
        auto count=view.objectives.items.size();
        Require(count==(held?5u:4u) && Goal("<LOC SCENARIO_0494>","complete")==held &&
                Goal("<LOC SCENARIO_0484>","complete","(1/1)") &&
                Goal("<LOC SCENARIO_0486>","complete","(3/3)") &&
                Goal("<LOC SCENARIO_0488>","complete","(1/1)") &&
                Goal("<LOC SCENARIO_0490>","complete","(1/1)"),"alliance mission goals");
        auto totals=Read(view.L,R"lua(
            local x=playerSync.operation
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local y=progress.UEF.SC2_CA_U06
            assert(x.success and x.campaignID=='UEF' and x.opKey=='SC2_CA_U06' and x.difficulty==2)
            assert(x.allPrimary and x.allSecondary and y.success and y.allPrimary and y.allSecondary)
            assert(y[2].allPrimary and y[2].allSecondary and y[2].ScoreSummary)
            assert(not progress.Illuminate or not progress.Illuminate.SC2_CA_I01 or not progress.Illuminate.SC2_CA_I01.allPrimary)
            assert(table.getsize(x.completedObjectives)==table.getsize(y.completedObjectives))
            for _,title in x.completedObjectives do assert(table.find(y.completedObjectives,title)) end
            return tostring(table.getsize(y.completedObjectives))
        )lua");
        Require(totals==std::to_string(count),"alliance profile goal count");
        completion.Check([&](ui::Scene& scene,const char* button) {
            if (std::string(button)=="btn_nextop") {
                for (int i=1;i<=6;++i) {
                    auto id=std::to_string(i);
                    auto* row=scene.Find(("g_obj_"+id).c_str());
                    auto* indicator=scene.Find(("obj_"+id+"_check").c_str());
                    bool reached=unsigned(i)<=count;
                    Require(row && row->visible==reached && (!reached || (indicator && indicator->visible)),
                            "alliance summary rows");
                }
                std::printf("alliance summary %zu completed goals\n",count);
            }
            click(scene,button);
        },"SC2_CA_U06","SC2_CA_I01");
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible,"alliance catalog");
        auto* illuminate=catalog.menu->Find("campaign_illuminate");
        auto* cybran=catalog.menu->Find("campaign_cybran");
        Require(illuminate && illuminate->enabled && cybran && !cybran->enabled &&
                !catalog.completed.count("SC2_CA_C01") && !catalog.completed.count("SC2_CA_I02"),
                "alliance faction progression");
        host.Click(*catalog.menu,"SelectFaction","Illuminate");
        auto* next=catalog.menu->Find("progress_sc2_ca_i01");
        Require(catalog.operation=="SC2_CA_I01" && catalog.completed.count("SC2_CA_I01") && next && next->enabled,
                "alliance Illuminate availability");
        catalog.Shutdown();
        std::printf("alliance victory SC2_CA_U06 goals %zu unlocked SC2_CA_I01 tick %d\n",count,view.sim.mTick);
    }
    // After the western relay, sweep from the nearest northern Kriptor
    // toward the eastern relay before the groups can reach the bridge.
    void Bridge() {
        for (int n=0;n<700 && !Goal("<LOC SCENARIO_0494>","complete");++n) {
            if (!Ready("uux0102") || !Ready("uul0001")) break;
            UserUnit* front=nullptr;
            for (auto& entry:view.orders.entities) {
                auto* u=dynamic_cast<UserUnit*>(entry.second);
                if (!u || u->mDead || !u->mBlueprint || u->mBlueprint->mBlueprintId!="uux0111") continue;
                if (!front || u->mPosition.z<front->mPosition.z) front=u;
            }
            if (front && n%14==0) {
                float z=front->mPosition.z;
                if (view.orders.Selected().empty()) Wing();
                AttackContact("uux0111",-1,z-8,z+8,4.f);
            }
            actions.Wait(3);
        }
        State();
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.KriptorsKilled and not i.P2_FailedHiddenObj2 and i.H2_obj10.Complete)
            for _,unit in i.KriptorList do assert(unit:IsDead()) end
        )lua");
        Require(Goal("<LOC SCENARIO_0494>","complete"),"alliance bridge defense");
        std::printf("alliance bridge protected tick %d\n",view.sim.mTick);
    }
    void Finish(stocktutorial::Completion& completion,const stocktutorial::Click& click,bool bridge) {
        Buy("UAB_VETERANCYEXPERIENCERATE",2);
        Buy("UAU_GUNSHIP",3);
        Buy("UAU_AC1000TERROR",6);
        Buy("UBB_BUILDCOST",1);
        Buy("UBB_BUILDTIME",2);
        // The PC panel accepts either prerequisite for mass income.
        Buy("UBB_RESEARCHINCOME",4);
        Buy("UBB_MASSINCOME",7);
        Buy("UAB_BUILDCOST",3);
        auto* first=actions.Own("uub0002").front();
        Focus(first->mPosition);
        actions.Select(*first);
        for (int i=0;i<28;++i) production.Queue(*first,"uua0101");
        Build("uub0702",446,507);
        Build("uub0702",439,507);
        Gantry(451,522);
        Build("uub0702",432,507);
        Build("uub0702",425,507);
        Build("uub0801",447,498);
        Build("uub0801",437,498);
        Build("uub0702",423,515);
        // Leave the passage between the two rows clear for the
        // commander on the way to the second gantry.
        Build("uub0702",417,507);
        Gantry(448,540);
        Buy("UBB_INCREASEHEALTH",3);
        Buy("UBU_SHIELDGENERATOR",4);
        Buy("UBU_LONGRANGEARTILLERY",8);
        Buy("UBU_NOAHUNITCANNON",12);
        Buy("UAB_HEALTH",4);
        State();
        for (int n=0;n<60 && !Goal("<LOC SCENARIO_0490>","complete","(1/1)");++n) actions.step();
        Require(Goal("<LOC SCENARIO_0490>","complete","(1/1)"),"alliance secondary goal");
        for (int n=0;n<75 && Ready("uux0102")<8;++n) {
            actions.Wait(25);
            if (n%16==0) State();
        }
        State();
        Require(Ready("uux0102")>=8 && Ready("uub0012")==2,"alliance strike force");
        if (bridge) Buy("UAB_TRAINING1",3);
        Deploy("uua0101",704,270);
        Wing();
        bool departing=Relay(1,149,bridge?0:390,false);
        if (bridge) {
            Buy("UAB_TRAINING2",4);
            Bridge();
            Buy("UAB_TRAINING3",5);
            departing=false;
        }
        departing=Relay(2,390,229,departing);
        Relay(3,229,0,departing);
        for (int n=0;n<500 && !Goal("<LOC SCENARIO_0488>","incomplete");++n) actions.step();
        Require(Goal("<LOC SCENARIO_0488>","incomplete","(0/1)"),"alliance Core Damage assignment");
        std::printf("alliance Core Damage assigned tick %d\n",view.sim.mTick);
        Strike("scb1601",182);
        for (int n=0;n<800 && !completion.host.dialog.IsOpen();++n) {
            actions.Wait(5);
            if (n%100==0) State();
        }
        Confirm(completion,click,bridge);
    }
};
} // namespace stockalliance
