#pragma once
#include "stock_campaign_orders.h"
#include <cstring>

namespace stockstrike {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

inline constexpr stockcampaign::Mission level{
    "SC2_CA_U03","UEF","uul0001","<LOC SCENARIO_0441>",2,2,440,1,0,0,0
};

using stockcampaign::Read;

struct Operation : stockcampaign::CampaignOrders {
    explicit Operation(stocktutorial::Orders& controls):CampaignOrders{controls,"strike"} {}
    // P1_PlayerUnitCheck can advance the mission after fifteen minutes.
    // Require the four actual deposits before that timer can fire.
    const int massDeadline=view.sim.mTick+900*10;

    void Opening() {
        auto& goals=view.objectives.items;
        Require(goals.size()==1 && goals[0]->title.find(level.objective)==0 &&
                goals[0]->progress=="(0/4)","Strike While Cold Mass Attack");
        Script(S,R"lua(
            assert(ScenarioInfo.PartNumber==1 and not ScenarioInfo.Options.NoNIS)
            assert(ScenarioInfo.M1_obj10.Active)
        )lua");
        MauiEvent mouse;
        mouse.type=MET_MouseEnter;
        mouse.x=640;
        mouse.y=360;
        actions.viewport.HandleEvent(mouse);
        actions.Wait(12);
        auto& camera=actions.Camera();
        auto& unit=actions.commander;
        const auto area=camera.playable;
        const auto marker=actions.Marker("PLAYER_CDR_START");
        std::printf("strike handoff at %.3f %.3f camera %.1f %.1f distance %.1f area %d %d %d %d\n",
                    unit.mPosition.x,unit.mPosition.z,camera.Focus().x,camera.Focus().z,camera.Distance(),
                    area.x0,area.y0,area.x1,area.y1);
        Require(!camera.IsNISMode() && area.x0==204 && area.y0==720 && area.x1==604 && area.y1==952 &&
                std::abs(camera.Distance()-100)<.1f && std::abs(camera.Focus().x-unit.mPosition.x)<.2f &&
                std::abs(camera.Focus().z-unit.mPosition.z)<.2f,"Strike While Cold initial camera");
        Require(std::hypot(unit.mPosition.x-marker.x,unit.mPosition.z-marker.z)<1.f,
                "Strike While Cold commander form-up");
        Script(S,"assert(ScenarioInfo.CDR_LANDED and not ScenarioInfo.PLAYER_CDR:IsUnitState('Attached'))");
        Script(view.L,"assert(not playerSync.inactive and not playerSync.locked and not playerSync.nis)");
        auto engineers=actions.Own("uul0002");
        auto naval=actions.Own("uub0003");
        auto air=actions.Own("uub0002");
        Require(engineers.size()==2 && naval.size()==1 && air.size()==1,"Strike While Cold home base");
        Require(Ready("uub0701")==2 && Ready("uub0301")==1,"Strike While Cold starting economy");
        actions.Select(unit);
        production.Place(unit,"uub0701",Deposit("Mass 17"));
        actions.Select(*engineers[0]);
        production.Place(*engineers[0],"uub0701",Deposit("Mass 15"));
        actions.Select(*engineers[1]);
        production.Place(*engineers[1],"uub0801",{345,0,909});
        actions.Select(*naval[0]);
        for (int i=0;i<3;++i) production.Queue(*naval[0],"uus0102");
        for (int i=0;i<9;++i) production.Queue(*naval[0],"uus0104");
        actions.Select(*air[0]);
        for (int i=0;i<4;++i) production.Queue(*air[0],"uua0101");
        for (int i=0;i<8;++i) production.Queue(*air[0],"uua0102");
        for (int i=0;i<9;++i) production.Queue(*air[0],"uua0101");
        for (int i=0;i<1600 && goals.size()<2;++i) actions.step();
        Require(goals.size()==2 && goals[1]->title.find("<LOC SCENARIO_0449>")==0,"Strike While Cold research");
        Script(S,"assert(ScenarioInfo.S2_obj10.Active and ScenarioInfo.ResearchData.ObjectiveUnlock[1]=='USU_BATTLESHIP')");
    }
    void WaterCheck() {
        auto& sim=view.sim;
        Require(sim.mWaterChecks && view.services.waterChecks,"Strike While Cold ocean setup");

        // Compare the player preview and simulation at the same locations.
        // Use a separate service to check the disabled case without changing
        // the actual match or issuing a construction order.
        WorldOrderServices disabled;
        disabled.map=sim.mMap;
        disabled.resources=sim.mResources;
        disabled.options=view.services.options;
        disabled.queryUnits=view.services.queryUnits;
        disabled.checkPlacement=true;
        disabled.waterChecks=false;
        struct Test { const char* id; int layers; };
        const Test types[]={{"uub0702",LAYER_Land},{"uub0003",LAYER_Water},
                            {"uux0104",LAYER_Water|LAYER_Sub}};
        for (auto type:types) {
            auto* bp=sim.mRules->FindUnit(RResId(type.id));
            Require(bp,"Strike While Cold placement blueprint");
            const bool power=type.layers==LAYER_Land;
            auto check=[&](SCoordsVec2 point,bool expected) {
                BuildSite terrain{},site{},user{},off{};
                bool map=sim.mMap->CanBuild(*bp,bp->mFootprint,point,*sim.mResources,terrain);
                bool vacant=sim.mOccupancy->CanBuild(*bp,bp->mFootprint,point,*sim.mResources,site,false);
                bool hud=actions.viewport.world.CanBuild(view.services,*bp,point,user);
                bool dry=actions.viewport.world.CanBuild(disabled,*bp,point,off);
                const int layer=expected?type.layers:0;
                Require(map==expected && vacant==expected && hud==expected && dry==(power && expected) &&
                        terrain.layers==layer && site.layers==layer && user.layers==layer,
                        "Strike While Cold construction layers");
            };
            check({375,889},power);      // dry land
            check({388,892},false);      // mixed shoreline
            check({451,906},!power);     // deep water beside the home base
            check({526,831},!power);     // Atlantis construction site
            check({541,818},!power);
        }
        std::puts("strike placement 15 combinations verified");
    }

    void ExperimentalTab() {
        production.Update();
        auto* tab=production.scene.Find("rb_tab_3");
        Require(tab && tab->visible && tab->enabled,"Strike While Cold Experimental tab");
        auto r=tab->rect;
        auto hit=production.bar.Hit((r.x0+r.x1)/2,(r.y0+r.y1)/2);
        Require(hit.control==tab && hit.index==3 &&
                hit.kind==ui::ConstructionBar::Kind::ConstructionTabSelect,
                "Strike While Cold Experimental tab target");
        Require(ui::construction::Activate(production.bar,hit,view.orders,{})==
                ui::construction::Result::Changed && production.bar.SelectedTab()==3,
                "Strike While Cold Experimental tab activation");
        std::puts("strike selected Experimental tab");
    }
    void Fleet() {
        auto factories=actions.Own("uub0003");
        Require(factories.size()==1,"Strike While Cold sea factory");
        Focus(factories[0]->mPosition);
        actions.Select(*factories[0]);
        for (int i=0;i<7;++i) production.Queue(*factories[0],"uus0105");
        auto air=actions.Own("uub0002");
        Require(air.size()==1,"Strike While Cold air factory");
        actions.Select(*air[0]);
        for (int i=0;i<14;++i) production.Queue(*air[0],"uua0101");
        auto& unit=actions.commander;
        actions.Select(unit);
        production.Place(unit,"uub0702",{375,0,889});
        std::printf("strike fleet queued tick %d\n",view.sim.mTick);
    }
    // The PC also releases BodyAim before a dying, moving Kraken sends
    // Stopped. Attribute only that exact script line and only on the frame
    // where the Kraken is dead and has no weapon. See check_kraken_probe.py.
    struct KrakenCallbacks final : LuaCallObserver {
        bool pending=false,observed=false,unexpected=false;
        void OnError(const char* method,const char* text) noexcept override {
            std::fprintf(stderr,"callback %s %s\n",method,text);
            const auto* script=std::strstr(text,"\\Units\\Cybran\\UCX0113\\");
            if (pending || observed || std::strcmp(method,"OnMotionHorzEventChange") || !script ||
                std::strcmp(script,"\\Units\\Cybran\\UCX0113\\UCX0113_script.lua:91: "
                                   "attempt to call method 'WeaponHasTarget' (a nil value)")) {
                unexpected=true;
                return;
            }
            pending=true;
        }
        void Check(Sim& sim) {
            Require(!unexpected,"unexpected Kraken callback error");
            if (!pending) return;
            Script(sim.mLua,R"lua(
                local k=ScenarioInfo.P2_Kraken
                assert(k and k:IsDead() and k.packed and k:GetWeapon("BodyAim")==nil)
            )lua");
            pending=false;
            observed=true;
            std::printf("strike Kraken PC stop callback after weapon cleanup tick %d\n",sim.mTick);
        }
    };
    void Kraken() {
        auto& goal=*view.objectives.items.at(3);
        Deploy("uua0101",528,580,true);
        Deploy("uus0102",520,581,true);
        Deploy("uus0104",535,560,true);
        // Enter the patrol area, watch the Kraken surface and follow its
        // dive after it takes damage. Use the actual vertical position.
        bool surfaced=false,dived=false;
        KrakenCallbacks callbacks;
        // The fleet can lose ships on the way in and need more than
        // four passes. Allow one more attack while the objective is open.
        constexpr int passes=5, samplesPerPass=80;
        for (int i=0;i<passes*samplesPerPass && goal.complete=="incomplete";++i) {
            for (int n=0;n<10;++n) {
                actions.step();
                callbacks.Check(view.sim);
            }
            if (goal.complete!="incomplete") break;
            if (i%40==0) {
                auto p=actions.Position("ScenarioInfo.P2_Kraken:GetPosition()");
                auto water=view.sim.mMap->WaterElevation();
                if (std::abs(p.y-water)<.2f) surfaced=true;
                if (surfaced && p.y<water-1.f) dived=true;
            }
            if (i%samplesPerPass==samplesPerPass/2) AttackContact("ucx0113");
            callbacks.Check(view.sim);
        }
        Require(surfaced && dived && goal.complete=="complete" && goal.progress=="(1/1)","Get Kraken");
        Script(S,"assert(ScenarioInfo.P2_Kraken:IsDead() and not ScenarioInfo.S1_obj10.Active)");
        callbacks.Check(view.sim);
        std::printf("strike Get Kraken surfaced and dived tick %d\n",view.sim.mTick);
    }
    // Issue a viewport order to a selected group. For the distant bay,
    // project terrain coordinates because mouse picking traces the seabed.
    void Islands() {
        Buy("USB_HEALTH",2);
        Buy("USB_REGENERATION",2);
        Buy("USB_HEALTH2",4);
        for (int i=0;i<120 && Ready("uua0101")<4;++i) actions.Wait(10);
        SelectGroup("uua0101");
        actions.Wheel(-3);
        gpg::Vector3 patrol{501,0,816};
        patrol.y=view.sim.mMap->SurfaceHeight(patrol.x,patrol.z);
        actions.RightClick(patrol,RULEUCC_Move);
        Buy("USU_BATTLESHIP",5);
        auto& research=*view.objectives.items.at(1);
        Require(research.complete=="complete" && research.progress=="(1/1)","Strike While Cold Poseidon");
        for (int i=0;i<210 && Ready("uua0102")<8;++i) actions.Wait(10);
        // The cruisers can already reach several of the marked extractors.
        // Send bombers against any sites they have not cleared.
        Focus({352,18,874});
        SelectGroup("uua0102");
        actions.Wheel(-3);
        for (auto name:{"UNIT_356","UNIT_350","UNIT_355","UNIT_347"}) {
            auto target=std::string("ScenarioInfo.UnitNames[2].")+name;
            auto living="local u="+target+" return u and not u:IsDead() and 'yes' or 'no'";
            if (Read(S,living)!="yes") continue;
            auto p=actions.Position(target+":GetPosition()");
            std::printf("strike extractor %s at %.1f %.1f tick %d\n",name,p.x,p.z,view.sim.mTick);
            actions.RightClick(p,RULEUCC_Attack);
            for (int i=0;i<210 && Read(S,living)=="yes" && !view.orders.Selected().empty();++i) actions.Wait(5);
            Require(Read(S,living)=="no","Strike While Cold enemy mass extractor");
        }
        Deploy("uua0102",516,813);
        // The destroyers can reach both distant deposits. Use the bombers'
        // torpedoes while the fleet forms, then send in the first engineer.
        for (int flight=0;flight<7 && !view.orders.Selected().empty();++flight) {
            const bool found=AttackContact("ucs0103",1,735,887,2.f);
            actions.Wait(found?120:65);
        }
        Deploy("uus0102",517,812);
        Deploy("uus0104",550,818);
        Deploy("uua0101",512,796);
        // The engineer floats across deep water. The commander walks on
        // the seabed and cannot cross the channel to the first island.
        const auto engineers=actions.Own("uul0002");
        Require(engineers.size()==2,"Strike While Cold engineers");
        auto builder=engineers.front()->mId;
        for (auto marker:{"Mass 22","Mass 16"}) Claim(marker,builder);
        // Move the escort up to cover the engineer on the far island.
        Deploy("uus0104",507,799);
        AttackContact("ucs0103",1,737,887,2.f);
        Deploy("uua0101",494,786);
        for (auto marker:{"Mass 14","Mass 20"}) Claim(marker,builder);
        // The objective counts simultaneous ownership. Replace any
        // extractor lost to a raid while the engineer crossed the bay.
        for (auto marker:{"Mass 14","Mass 20","Mass 16","Mass 22"}) {
            if (HasExtractor(Deposit(marker))) continue;
            std::printf("strike replacing %s tick %d\n",marker,view.sim.mTick);
            Claim(marker,builder);
        }
        auto& goal=*view.objectives.items.at(0);
        std::printf("strike ownership %s %s tick %d\n",goal.progress.c_str(),goal.complete.c_str(),view.sim.mTick);
        for (int t=0;t<150 && goal.complete=="incomplete";++t) actions.step();
        Require(goal.complete=="complete" && goal.progress=="(4/4)" && view.sim.mTick<massDeadline,"Mass Attack");
        std::printf("strike mass attack %s tick %d\n",goal.progress.c_str(),view.sim.mTick);
        for (int i=0;i<1500 && view.objectives.items.size()<4;++i) actions.step();
        auto& goals=view.objectives.items;
        Require(goals.size()==4 && goals[2]->title.find("<LOC SCENARIO_0443>")==0 &&
                goals[3]->title.find("<LOC SCENARIO_0447>")==0,"End Gauge and Get Kraken");
        Script(S,R"lua(
            assert(ScenarioInfo.PartNumber==2 and not ScenarioInfo.M1_obj10.Active)
            assert(ScenarioInfo.M2_obj10.Active and ScenarioInfo.S1_obj10.Active)
        )lua");
        std::printf("strike phase two tick %d\n",view.sim.mTick);
        Carrier(builder);
    }

    void Carrier(EntId builder) {
        Buy("USB_BUILDCOST",1);
        Buy("USB_SIGHT",2);
        Buy("USB_SONAR",3);
        Buy("USU_ATLANTIS",8);
        WaterCheck();
        auto* engineer=view.receiver.FindUnit(builder);
        Require(engineer && !engineer->mDead && engineer->mBlueprint &&
                engineer->mBlueprint->mBlueprintId=="uul0002","Strike While Cold carrier builder");
        Focus(engineer->mPosition);
        if (!view.driver.mSelection.Contains(builder.value)) actions.Select(*engineer);
        actions.Wheel(-1);
        ExperimentalTab();
        production.Place(*engineer,"uux0104",{526,0,831});
        for (int i=0;i<240 && !Ready("uux0104");++i) actions.Wait(10);
        Require(Ready("uux0104")==1,"Strike While Cold Atlantis II");
        auto& goals=view.objectives.items;
        for (int t=0;t<300 && goals.size()<5;++t) actions.step();
        Require(goals.size()==5 && goals[4]->title.find("<LOC SCENARIO_0451>")==0 &&
                goals[4]->complete=="complete","Master of the Seas");
        Script(S,"assert(ScenarioInfo.H1_obj10 and ScenarioInfo.M2_obj10.Active)");
        std::printf("strike Master of the Seas tick %d\n",view.sim.mTick);
    }

    void AirSupport() {
        Buy("UAB_VETERANCYEXPERIENCERATE",2);
        Buy("UAU_GUNSHIP",3);
        Buy("UAB_BUILDCOST",3);
        Buy("UAB_BUILDTIME",3);
        Buy("UAB_TRAINING1",3);
        Buy("UAB_TRAINING2",4);
        auto air=actions.Own("uub0002");
        Require(air.size()==1,"Strike While Cold air reinforcements");
        Focus(air.front()->mPosition);
        actions.Select(*air.front());
        for (int i=0;i<26;++i) production.Queue(*air.front(),"uua0101");
        for (int i=0;i<14;++i) production.Queue(*air.front(),"uua0103");
        auto& commander=actions.commander;
        actions.Select(commander);
        production.Place(commander,"uub0002",{372,0,871});
        auto engineers=actions.Own("uul0002");
        auto nearest=std::find_if(engineers.begin(),engineers.end(),[](auto* u){return u->mPosition.x<410;});
        Require(nearest!=engineers.end(),"Strike While Cold base engineer");
        actions.Select(**nearest);
        production.Place(**nearest,"uub0002",{356,0,842});
        for (int i=0;i<235 && Ready("uub0002")<3;++i) actions.Wait(10);
        Require(Ready("uub0002")==3,"Strike While Cold air expansion");
        for (auto* field:actions.Own("uub0002")) {
            if (field==air.front()) continue;
            actions.Select(*field);
            for (int i=0;i<42;++i) production.Queue(*field,"uua0103");
        }
        // Leave enough aircraft to fight the three veterancy-five
        // Megaliths after Gauge escapes and the initial escort is lost.
        for (int i=0;i<1200 && Ready("uua0103")<78;++i) actions.Wait(10);
        Buy("UAB_TRAINING3",5);
        Buy("USP_STACKEDCANNONS",6);
        Require(Ready("uua0103")>=78 && Ready("uus0105")>0,"Strike While Cold combined assault");
        std::printf("strike assault %d battleships %d fighters %d gunships tick %d\n",
                    Ready("uus0105"),Ready("uua0101"),Ready("uua0103"),view.sim.mTick);
    }
    void Gauge() {
        AirSupport();
        auto& gauge=*view.objectives.items.at(2);
        Deploy("uus0104",612,482,true);
        if (Ready("uux0104")) Deploy("uux0104",592,510,true);
        Deploy("uus0105",606,466,true);
        Deploy("uua0101",569,498,true);
        Deploy("uua0103",619,450,true,"ucl0001");
        for (int i=0;i<460 && gauge.complete=="incomplete";++i) {
            actions.Wait(10);
            if (i%25==15 && !actions.Camera().IsNISMode()) AttackContact("ucl0001");
        }
        // The script awards End Gauge manually when he gates out. The
        // kill counter stays at 0/1, so verify the escape and his replacement.
        Require(gauge.complete=="complete","End Gauge");
        for (int i=0;i<700 && view.objectives.items.size()<6;++i) actions.step();
        Script(S,R"lua(
            assert(ScenarioInfo.P2_GaugeDefeated and ScenarioInfo.GaugeHasEscaped)
            assert(table.getsize(ScenarioInfo.P2_MegalithUnits)==3)
        )lua");
        std::printf("strike Gauge escaped tick %d\n",view.sim.mTick);
        auto& left=*view.objectives.items.at(5);
        Require(left.title.find("<LOC SCENARIO_0445>")==0,"Left Behind assignment");
        for (int i=0;i<460 && left.complete=="incomplete";++i) {
            actions.Wait(10);
            if (i%10==5 && !actions.Camera().IsNISMode())
                AttackContact("ucx0101",1,0,0,3.5f);
        }
        Require(left.complete=="complete" && left.progress=="(3/3)","Left Behind");
        Script(S,"assert(ScenarioInfo.VictoryTracker==3)");
        std::printf("strike Left Behind %s tick %d\n",left.progress.c_str(),view.sim.mTick);
    }
    void Finish(stockcampaign::LaunchHost& host,const stocktutorial::Click& click) {
        Fleet();
        Kraken();
        stocktutorial::Completion completion(host,production);
        Gauge();
        for (int i=0;i<1500 && !host.dialog.IsOpen();++i) actions.step();
        completion.Check(click,"SC2_CA_U03","SC2_CA_U04");
        Script(view.L,R"lua(
            local result=playerSync.operation
            assert(result.opKey=='SC2_CA_U03' and result.campaignID=='UEF' and result.difficulty==2)
            local progress=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local entry=progress.UEF.SC2_CA_U03
            assert(entry.success and entry.allPrimary and entry.allSecondary)
            assert(entry[2].allPrimary and entry[2].allSecondary and entry[2].ScoreSummary)
        )lua");
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible,"Strike While Cold campaign catalog");
        auto* next=catalog.menu->Find("progress_sc2_ca_u04");
        auto* later=catalog.menu->Find("progress_sc2_ca_u05");
        Require(catalog.operation=="SC2_CA_U04" && catalog.completed.count("SC2_CA_U04") &&
                !catalog.completed.count("SC2_CA_U05") && next && next->enabled && later && !later->enabled,
                "Strike While Cold U04 availability");
        catalog.Shutdown();
        std::printf("strike victory SC2_CA_U03 goals %zu unlocked SC2_CA_U04 tick %d\n",
                    view.objectives.items.size(),view.sim.mTick);
    }
    bool HasExtractor(gpg::Vector3 deposit) {
        for (auto* u:actions.Own("uub0701")) {
            auto p=u->mPosition;
            if (!u->mBeingBuilt && std::abs(p.x-deposit.x)<.2f && std::abs(p.z-deposit.z)<.2f) return true;
        }
        return false;
    }
    void Claim(const char* marker,EntId id) {
        const char* funds="return ArmyBrains[1]:GetEconomyStored('MASS')>=200 and 'yes' or 'no'";
        for (int t=0;t<180 && Read(S,funds)!="yes";++t) actions.Wait(10);
        auto deposit=Deposit(marker);
        auto* engineer=view.receiver.FindUnit(id);
        Require(engineer && !engineer->mDead && engineer->mBlueprint &&
                engineer->mBlueprint->mBlueprintId=="uul0002","Strike While Cold island engineer");
        auto& builder=*engineer;
        Focus(builder.mPosition);
        if (!view.driver.mSelection.Contains(id.value)) actions.Select(builder);
        actions.Wheel(-2);
        production.Place(builder,"uub0701",deposit);
        for (int i=0;i<150 && !HasExtractor(deposit);++i) {
            actions.Wait(10);
            auto* u=view.receiver.FindUnit(id);
            if (!u || u!=&builder || u->mDead)
                throw std::runtime_error(std::string("Strike While Cold engineer lost at ")+marker);
        }
        Require(HasExtractor(deposit),"Strike While Cold island extractor");
        std::printf("strike claimed %s tick %d\n",marker,view.sim.mTick);
    }
};
} // namespace stockstrike
