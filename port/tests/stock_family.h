#pragma once
#include "stock_campaign_orders.h"
#include "../src/moho/GameLightFx.h"
#include "../src/moho/UserLuaConsole.h"
#include <cstdio>

namespace stockfamily {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using stockcampaign::Read;
inline constexpr stockcampaign::Mission level{
    "SC2_CA_U05","UEF","uul0001","<LOC SCENARIO_0471>",3,49,1466,1,0,0,0
};

struct Operation : stockcampaign::CampaignOrders {
    explicit Operation(stocktutorial::Orders& controls):CampaignOrders{controls,"family"} {}
    bool Goal(const char* title,const char* status,const char* progress=nullptr) const {
        for (const auto& item:view.objectives.items)
            if (item && item->title.find(title)==0)
                return item->complete==status && (!progress || item->progress==progress);
        return false;
    }
    int stream=-1,west=0,east=0,south=0,alert=0,fourAircraft=0,training=1;
    bool leaving=false;

    void Evacuation() {
        // Sample scripted transports near all three sets of landing sites.
        // The mission timer itself succeeds even if no transport moved.
        auto status=Read(S,R"lua(
            local transports=ArmyBrains[3]:GetListOfUnits(categories.uia0901,false)
            local m=Scenario.MasterChain._MASTERCHAIN_.Markers
            local count={0,0,0}
            for _,v in transports do
                local p=v:GetPosition()
                for side,name in {'WEST','EAST','SOUTH'} do
                    local n=(side==3) and 6 or 3
                    for i=1,n do
                        local point=m['TRANS_LANDING_'..name..'_0'..i].position
                        local dx,dz=p[1]-point[1],p[3]-point[3]
                        if dx*dx+dz*dz<144 then count[side]=count[side]+1 break end
                    end
                end
            end
            return string.format('%d %d %d %d %d %d',table.getn(transports),count[1],count[2],count[3],
                    ScenarioInfo.P1_StreamLevel,ScenarioInfo.P1_AllowTransports and 1 or 0)
        )lua");
        int active,w,e,s,wave,allowed;
        Require(std::sscanf(status.c_str(),"%d %d %d %d %d %d",&active,&w,&e,&s,&wave,&allowed)==6,
                "family evacuation sample");
        if (stream<0) Require(active==12 && allowed,"family initial transports");
        if (wave!=stream) {
            Require(wave==stream+1,"family attack stream sequence");
            stream=wave;
            std::printf("family stream %d transports %d tick %d\n",stream,active,view.sim.mTick);
        }
        west=std::max(west,w);
        east=std::max(east,e);
        south=std::max(south,s);
        if (!allowed && active>0 && active<12) leaving=true;
    }

    void Frame() {
        const auto tick=view.sim.mTick;
        // Observe the transport phase independently of research waits.
        if (tick<7400) {
            if (tick%100==50) Evacuation();
            if (!fourAircraft && tick%5==0 && Ready("uux0102")>=4) {
                fourAircraft=tick;
                std::printf("family four AC-1000s active tick %d\n",fourAircraft);
            }
        } else if (!alert && tick%5==0 && tick<8000) {
            // NuclearLaunchDetected starts its short-lived notification
            // immediately after LightFxStartSequence('nuke_launch').
            if (Read(S,"local vo=ArmyBrains[1].VOTable return vo and vo.NuclearLaunchDetected and 'yes' or 'no'")=="yes") {
                alert=tick;
                Require(!UserLuaConsole::Current().Lighting().Enabled(),"family lighting device");
                std::printf("family nuclear launch detected with lighting disabled tick %d\n",alert);
            }
        }
    }

    void ExperimentalTab() {
        production.Update();
        auto* button=production.scene.Find("rb_tab_3");
        Require(button && button->visible && button->enabled &&
                button->userData==int(ui::ConstructionTab::Experimental),"family experimental tab");
        auto& r=button->rect;
        auto hit=production.bar.Hit((r.x0+r.x1)/2,(r.y0+r.y1)/2);
        Require(hit.control==button && hit.kind==ui::ConstructionBar::Kind::ConstructionTabSelect &&
                ui::construction::Activate(production.bar,hit,view.orders,{})==ui::construction::Result::Changed,
                "family experimental tab hit");
        Require(production.bar.SelectedTab()==3,"family experimental construction page");
    }

    // Keep the AC-1000s close to their escort while the fourth is built.
    void Experimenter(UserUnit& unit,UserUnit& first,const std::vector<UserUnit*>& engineers) {
        Buy("UAU_AC1000TERROR",6);
        actions.Select(first);
        for (int i=0;i<27;++i) production.Queue(first,"uua0101");
        actions.Select(unit);
        ExperimentalTab();
        production.Place(unit,"uub0012",{500,0,618});
        for (auto* engineer:engineers) {
            actions.Select(*engineer);
            production.Place(*engineer,"uub0702",{engineer->mPosition.x,0,610});
        }
        for (int i=0;i<100 && (!Ready("uub0012") || Ready("uub0702")<5);++i) actions.Wait(10);
        Require(Ready("uub0012") && Ready("uub0702")==5,"family air gantry and grid");
        auto gantries=actions.Own("uub0012");
        actions.Select(*gantries.front());
        for (int i=0;i<8;++i) production.Queue(*gantries.front(),"uux0102");
        actions.Select(unit);
        production.Place(unit,"uub0801",{499,0,600});
        actions.Select(*engineers[0]);
        production.Place(*engineers[0],"uub0801",{535,0,602});
        actions.Select(*engineers[1]);
        ExperimentalTab();
        production.Place(*engineers[1],"uub0012",{484,0,612});
        actions.Select(*engineers[2]);
        production.Place(*engineers[2],"uub0702",{522,0,611});
        Buy("ULB_RANGE",3);
        Buy("ULU_ARTILLERY",3);
        for (int i=0;i<30 && (!Goal("<LOC SCENARIO_0475>","incomplete") || Ready("uub0012")<2);++i) {
            actions.Wait(70);
        }
        Require(Goal("<LOC SCENARIO_0475>","incomplete","(0/1)") && Ready("uub0801")>=2 && Ready("uub0012")==2,
                "family research assignment and base construction");
        auto second=actions.Own("uub0012");
        for (auto* field:second) if (field!=gantries.front()) {
            actions.Select(*field);
            for (int i=0;i<8;++i) production.Queue(*field,"uux0102");
        }
        actions.Select(unit);
        MoveSelected("uul0001",500,637);
        Deploy("uua0101",504,600);
        Buy("ULP_DOUBLEBARREL",8);
        if (Ready("uux0102")) Deploy("uux0102",508,660);
        Buy("ULB_DAMAGE",5);
        Deploy("uua0101",504,596);
        if (Ready("uux0102")) Deploy("uux0102",509,659);
        for (int n=0;n<3;++n) {
            actions.Wait(400);
            if (Ready("uux0102")) Deploy("uux0102",506,661);
        }
        Buy("ULU_KINGKRIPTOR",11);
        Require(Goal("<LOC SCENARIO_0475>","complete","(1/1)"),"family research success");
        Deploy("uua0101",504,601);
        if (Ready("uux0102")) Deploy("uux0102",507,657);
        for (int i=0;i<47 && !Goal("<LOC SCENARIO_0477>","incomplete");++i) {
            actions.Wait(210);
            if (i%2==1 && view.sim.mTick<7090 && Ready("uux0102")) Deploy("uux0102",503,654);
            if (i==3 && view.sim.mTick<6900) Deploy("uua0101",510,598);
        }
    }

    // A separate conventional wing takes both objectives in either order.
    void Reinforce(UserUnit& unit,UserUnit& first,const std::vector<UserUnit*>& engineers) {
        Buy("UAB_BUILDCOST",3);
        Buy("UAB_BUILDTIME",3);
        actions.Select(first);
        for (int i=0;i<28;++i) production.Queue(first,"uua0101");
        for (int i=0;i<56;++i) production.Queue(first,"uua0103");
        actions.Select(unit);
        production.Place(unit,"uub0002",{500,0,618});
        actions.Select(*engineers[0]);
        production.Place(*engineers[0],"uub0002",{535,0,605});
        actions.Select(*engineers[1]);
        production.Place(*engineers[1],"uub0702",{485,0,608});
        actions.Select(*engineers[2]);
        production.Place(*engineers[2],"uub0801",{515,0,606});
        Buy("ULB_RANGE",3);
        Buy("ULU_ARTILLERY",3);
        for (int i=0;i<100 && Ready("uub0002")<3;++i) actions.Wait(10);
        Require(Ready("uub0002")==3,"family airfields");
        auto hangars=actions.Own("uub0002");
        for (auto* field:hangars) if (field!=&first) {
            actions.Select(*field);
            for (int i=0;i<56;++i) production.Queue(*field,"uua0103");
        }
        actions.Select(unit);
        production.Place(unit,"uub0801",{497,0,600});
        actions.Select(*engineers[0]);
        production.Place(*engineers[0],"uub0702",{527,0,620});
        actions.Select(*engineers[1]);
        production.Place(*engineers[1],"uub0801",{482,0,598});
        for (int i=0;i<24 && !Goal("<LOC SCENARIO_0475>","incomplete");++i) actions.Wait(70);
        Require(Goal("<LOC SCENARIO_0475>","incomplete","(0/1)") && Ready("uub0801")>=2,
                "family research assignment and base construction");
        Deploy("uua0101",504,592);
        Buy("ULP_DOUBLEBARREL",8);
        Buy("ULB_DAMAGE",5);
        Deploy("uua0101",504,596);
        actions.Wait(1200);
        Buy("ULU_KINGKRIPTOR",11);
        Require(Goal("<LOC SCENARIO_0475>","complete","(1/1)"),"family research success");
        Deploy("uua0101",504,602);
        Buy("UAB_HEALTH",4);
        Buy("UAP_SHIELDS",6);
        for (int i=0;i<47 && !Goal("<LOC SCENARIO_0477>","incomplete");++i) {
            actions.Wait(210);
            if (i==3 && view.sim.mTick<6900) Deploy("uua0101",510,598);
        }
    }

    void Base() {
        MauiEvent mouse;
        mouse.type=MET_MouseEnter;
        mouse.x=640;
        mouse.y=360;
        actions.viewport.HandleEvent(mouse);
        actions.Wait(12);
        auto& camera=actions.Camera();
        auto& unit=actions.commander;
        const auto area=camera.playable;
        std::printf("family handoff at %.3f %.3f camera %.1f %.1f distance %.1f area %d %d %d %d\n",
                    unit.mPosition.x,unit.mPosition.z,camera.Focus().x,camera.Focus().z,camera.Distance(),
                    area.x0,area.y0,area.x1,area.y1);
        Require(std::abs(unit.mPosition.x-499.5f)<.1f && std::abs(unit.mPosition.z-610.f)<.1f,"Fort Burke commander");
        Require(area.x0==276 && area.y0==484 && area.x1==732 && area.y1==784 && Goal("<LOC SCENARIO_0471>","incomplete"),
                "Fort Burke starter area");
    }

    void Opening(bool hidden) {
        auto& unit=actions.commander;
        auto& camera=actions.Camera();
        auto air=actions.Own("uub0002");
        auto engineers=actions.Own("uul0002");
        Require(Ready("uub0011")==1 && air.size()==1 && engineers.size()==3,"Fort Burke starting base");
        Buy("UAB_VETERANCYEXPERIENCERATE",2);
        Buy("UAU_GUNSHIP",3);
        if (hidden) Experimenter(unit,*air.front(),engineers);
        else Reinforce(unit,*air.front(),engineers);
        for (int i=0;i<300 && actions.Camera().IsNISMode();++i) actions.step();
        Script(view.L,"assert(not playerSync.inactive and not playerSync.locked and not playerSync.nis)");
        const auto expanded=camera.playable;
        std::printf("family second handoff %.1f %.1f distance %.1f area %d %d %d %d\n",
                    camera.Focus().x,camera.Focus().z,camera.Distance(),expanded.x0,expanded.y0,expanded.x1,expanded.y1);
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.PartNumber==2 and i.P1_StreamLevel==3 and not i.P1_AllowTransports and not i.StreamAttackAllowed)
            assert(table.getn(ArmyBrains[3]:GetListOfUnits(categories.uia0901,false))==0)
            assert(i.M1_obj10.Complete and i.S1_obj10.Complete)
            assert(i.M2_obj10.Active and i.M3_obj10.Active and not i.VictoryTracker)
            assert(not i.P1_ENEM01_NukeLauncher1:IsDead() and not i.P1_ENEM01_NukeLauncher2:IsDead())
            assert(not i.EnemyCommander:IsDead())
        )lua");
        Require(Goal("<LOC SCENARIO_0471>","complete") && Goal("<LOC SCENARIO_0473>","incomplete","(0/1)") &&
                Goal("<LOC SCENARIO_0475>","complete","(1/1)") && Goal("<LOC SCENARIO_0477>","incomplete","(0/2)") &&
                Goal("<LOC SCENARIO_0479>","complete")==hidden && view.objectives.items.size()==(hidden?5u:4u),"family second objectives");
        std::printf("family landings west %d east %d south %d evacuated tick %d\n",west,east,south,view.sim.mTick);
        Require(expanded.x0==128 && expanded.y0==116 && expanded.x1==928 && expanded.y1==796,"family expanded area");
        Require(stream==3 && west && east && south && leaving && alert,"family transport and launch sequence");
        if (hidden) {
            Script(S,"assert(ScenarioInfo.H1_obj10 and ScenarioInfo.H1_obj10.Complete)");
            Require(fourAircraft!=0,"family four active experimentals");
            std::printf("family Experimenter complete tick %d\n",view.sim.mTick);
        } else {
            Script(S,"assert(not ScenarioInfo.H1_obj10)");
            Require(fourAircraft==0 && Ready("uua0103")>0,"family conventional aircraft");
            std::printf("family Broadswords %d tick %d\n",Ready("uua0103"),view.sim.mTick);
        }
    }

    void Gather(const char* id,float x,float z) {
        Require(Ready(id)>0,"family group");
        for (int i=0;i<8 && actions.Camera().Distance()>450;++i) actions.Wheel(1);
        auto group=actions.Own(id);
        Require(!group.empty(),"family flight");
        Focus(group.front()->mPosition);
        for (int i=0;i<9 && actions.Camera().Distance()<800;++i) actions.Wheel(-1);
        SelectGroup(id);
        MoveSelected(id,x,z);
    }

    void Train() {
        if (training>5 || actions.Camera().IsNISMode()) return;
        auto funds=std::string("return ArmyBrains[1]:GetEconomyStored('RESEARCH')>=")+
            std::to_string(training+2)+" and 'yes' or 'no'";
        if (Read(S,funds)=="yes") {
            Buy(("UAB_TRAINING"+std::to_string(training)).c_str(),training+2);
            ++training;
        }
    }

    struct Targets {
        unsigned progress=0;
        int silos=0;
        bool commander=false;
    };
    Targets Observe(const Targets& prior,bool lynchFirst) {
        // Sample the HUD after delivery of the sim update. HandlePossibleVictory
        // calls the final cinematic before it forces the third unit's death.
        bool dead=Goal("<LOC SCENARIO_0473>","complete","(1/1)");
        int destroyed=Goal("<LOC SCENARIO_0477>","complete","(2/2)")?2:
                      Goal("<LOC SCENARIO_0477>","incomplete","(1/2)")?1:0;
        Require((!prior.commander || dead) && destroyed>=prior.silos,"family progress regressed");
        if (dead!=prior.commander) {
            Script(S,"assert(ScenarioInfo.EnemyCommander:IsDead() and ScenarioInfo.M2_obj10.Complete)");
            std::printf("family Following Orders 1/1 tick %d\n",view.sim.mTick);
        }
        if (destroyed!=prior.silos) {
            Script(S,destroyed==1?
                "assert(ScenarioInfo.P1_ENEM01_NukeLauncher1:IsDead()~=ScenarioInfo.P1_ENEM01_NukeLauncher2:IsDead())":
                "assert(ScenarioInfo.M3_obj10.Complete)");
            std::printf("family Nuke Nuker %d/2 tick %d\n",destroyed,view.sim.mTick);
        }
        unsigned progress=unsigned(dead)+unsigned(destroyed);
        if (progress && progress<3)
            Require(lynchFirst==dead,"family alternate mission branch");
        Require(progress<=prior.progress+1,"family target progress skipped");
        return {progress,destroyed,dead};
    }

    void SendFirstWing() {
        // Lynch's scripted blast reaches well beyond the gunships' range.
        // Shift-select a first wing and leave the rest for the two silos.
        auto group=actions.Own("uua0103");
        Require(!group.empty(),"family gunship assembly");
        Focus(group.front()->mPosition);
        std::vector<EntId> available;
        for (auto* u:actions.Own("uua0103"))
            if (!u->mBeingBuilt) available.push_back(u->mId);
        unsigned count=0;
        for (auto id:available) {
            auto* u=view.receiver.FindUnit(id);
            if (!u || u->mDead) continue;
            actions.Aim(u->mPosition);
            u=view.receiver.FindUnit(id);
            if (!u || u->mDead || Hover(actions.Camera().Project(u->mPosition)).target.Get()!=u) continue;
            actions.Select(*u,false,count!=0);
            if (++count==27) break;
        }
        auto selected=view.orders.Selected().size();
        Require(selected==count && selected>=20 && selected<available.size(),"family split wing");
        std::printf("family group uua0103 %zu first wave of %zu tick %d\n",selected,available.size(),view.sim.mTick);
        for (int i=0;i<9 && actions.Camera().Distance()<800;++i) actions.Wheel(-1);
        MoveSelected("uua0103",516,324);
    }

    void Engage(bool lynchFirst) {
        for (int i=0;i<2;++i) Train();
        // Launch when the required force is ready. Idling under fire while
        // waiting for seven extra gunships can lose the whole attack group.
        constexpr int strikeSize=55;
        for (int n=0;n<120 && Ready("uua0103")<strikeSize;++n) actions.Wait(10);
        Require(Ready("uua0103")>=strikeSize,"family strike force");
        Gather("uua0101",lynchFirst?507:424,lynchFirst?322:440);
        if (lynchFirst) SendFirstWing();
        else Gather("uua0103",426,447);
        Focus({435,view.sim.mMap->SurfaceHeight(435,425),425});
        int next=0;
        Targets targets;
        bool regroup=false;
        for (int t=0;t<1650 && targets.progress<3 && Ready("uul0001");++t) {
            actions.Wait(10);
            targets=Observe(targets,lynchFirst);
            if (targets.progress==3 || ThirdTarget()) continue;
            Train();
            if (lynchFirst && targets.commander && !regroup) {
                // Send the reserve as soon as the cinematic releases the camera.
                if (Ready("uua0103")<18 || actions.Camera().IsNISMode()) continue;
                Gather("uua0103",426,447);
                Focus({435,view.sim.mMap->SurfaceHeight(435,425),425});
                regroup=true;
                next=t;
            } else if (view.orders.Selected().empty() && Ready("uua0103")>=37 && !actions.Camera().IsNISMode()) {
                Gather("uua0103",511,382);
                Focus({520,view.sim.mMap->SurfaceHeight(520,412),412});
            }
            if (actions.Camera().IsNISMode() || t<next || view.orders.Selected().empty()) continue;
            const bool commander=Goal("<LOC SCENARIO_0473>","incomplete") &&
                                 (lynchFirst || Goal("<LOC SCENARIO_0477>","complete"));
            if (commander?AttackContact("uul0001",1,230,390,1.8f):AttackContact("uub0107",1,350,450,1.8f))
                next=t+8;
        }
        Require(targets.progress==3,"family three targets destroyed");
    }

    bool ThirdTarget() {
        return Read(S,"return ScenarioInfo.VictoryTracker==3 and 'yes' or 'no'")=="yes";
    }

    void Loss(stocktutorial::Completion& completion,const stocktutorial::Click& click) {
        // Send the unsupported commander into the northern approach. Let the
        // scripted attackers trigger the normal operation failure handling.
        auto& host=completion.host;
        actions.Select(actions.commander);
        MoveSelected("uul0001",510,526);
        bool advanced=false;
        bool counterattack=false;
        for (int n=0;n<14500 && !host.dialog.IsOpen();++n) {
            actions.step();
            if (!counterattack && Goal("<LOC SCENARIO_0477>","incomplete") &&
                !actions.Camera().IsNISMode() && Ready("uul0001")) {
                counterattack=true;
                Deploy("uul0001",492,414);
            }
            for (auto* unit:actions.Own("uul0001")) if (unit->mPosition.z<580) advanced=true;
        }
        std::printf("family loss advance %d commander %d dialog %d tick %d\n",int(advanced),Ready("uul0001"),
                    int(host.dialog.IsOpen()),view.sim.mTick);
        Require(advanced && !Ready("uul0001") && host.dialog.IsOpen() && host.dialog.Current(),"family commander loss");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and not i.OpVictorious and i.PLAYER_CDR:IsDead())
        )lua");
        Script(view.L,R"lua(
            local x=playerSync.operation
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF
            local y=progress.SC2_CA_U05
            assert(x and not x.success and x.opKey=='SC2_CA_U05' and x.difficulty==2)
            assert(not x.allPrimary and not y.success and not y.allPrimary)
            assert(not y[2].allPrimary and y[2].ScoreSummary)
            assert(not progress.SC2_CA_U06 or not progress.SC2_CA_U06.allPrimary)
        )lua");
        auto* text=host.dialog.Current()->Find("t_dialog");
        Require(text && text->style.text=="Operation failed","family loss dialog");
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=completion.results.summary;
        Require(summary.active && summary.scene && summary.operation=="SC2_CA_U05","family loss summary");
        auto* fail=summary.scene->Find("op_failed");
        auto* win=summary.scene->Find("op_completed");
        auto* next=summary.scene->Find("btn_nextop");
        std::string mission;
        Require(fail && fail->visible && win && !win->visible && next && !next->visible &&
                !summary.NextOperation(mission),"family loss indicators");
        std::string restart;
        for (auto* item:summary.scene->Layers()) {
            if (!item || !item->visible || !item->enabled) continue;
            for (const auto& event:item->events)
                for (const auto& action:event.second)
                    if (action.name=="RestartOp") restart=item->name;
        }
        Require(!restart.empty(),"family restart control");
        click(*summary.scene,restart.c_str());
        stockplay::SessionChange change;
        Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Restart,
                "family restart request");
        std::printf("family loss U06 unavailable restart %s tick %d\n",restart.c_str(),view.sim.mTick);
        completion.results.Shutdown();
    }

    void Finish(stocktutorial::Completion& completion,const stocktutorial::Click& click,bool lynchFirst) {
        auto& host=completion.host;
        Engage(lynchFirst);
        Require(ThirdTarget(),"family victory tracker");
        for (int i=0;i<1600 && !host.dialog.IsOpen();++i) actions.step();
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and i.OpVictorious and i.VictoryTracker==3)
            assert(i.M2_obj10.Complete and i.M3_obj10.Complete and table.getn(i.AssignedObjectives)==4)
            assert(i.EnemyCommander:IsDead() and i.P1_ENEM01_NukeLauncher1:IsDead() and i.P1_ENEM01_NukeLauncher2:IsDead())
        )lua");
        Require(view.objectives.items.size()==4 && Goal("<LOC SCENARIO_0473>","complete","(1/1)") &&
                Goal("<LOC SCENARIO_0477>","complete","(2/2)"),"family target totals");
        Script(view.L,R"lua(
            local x=playerSync.operation
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF
            local y=progress.SC2_CA_U05
            assert(x.success and x.campaignID=='UEF' and x.opKey=='SC2_CA_U05' and x.difficulty==2)
            assert(x.allPrimary and x.allSecondary and y.success and y.allPrimary and y.allSecondary)
            assert(y[2].allPrimary and y[2].allSecondary and y[2].ScoreSummary)
            assert(not progress.SC2_CA_U06 or not progress.SC2_CA_U06.allPrimary)
            assert(table.getsize(x.completedObjectives)==4 and table.getsize(y.completedObjectives)==4)
            for _,title in x.completedObjectives do assert(table.find(y.completedObjectives,title)) end
        )lua");
        completion.Check([&](ui::Scene& scene,const char* button) {
            if (std::string(button)=="btn_nextop") {
                auto* last=scene.Find("obj_4_check");
                auto* extra=scene.Find("g_obj_5");
                Require(last && last->visible && extra && !extra->visible,"family four result rows");
                std::puts("family summary four completed goals");
            }
            click(scene,button);
        },"SC2_CA_U05","SC2_CA_U06");
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible,"Factions or Family Plan campaign catalog");
        auto* next=catalog.menu->Find("progress_sc2_ca_u06");
        Require(catalog.operation=="SC2_CA_U06" && catalog.completed.count("SC2_CA_U06") && next && next->enabled,
                "Factions or Family Plan U06 availability");
        catalog.Shutdown();
        std::printf("family victory SC2_CA_U05 %s goals %zu unlocked SC2_CA_U06 tick %d\n",
                    lynchFirst?"Lynch first":"silos first",view.objectives.items.size(),view.sim.mTick);
    }
};
} // namespace stockfamily
