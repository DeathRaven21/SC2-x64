#pragma once
#include "stock_campaign_orders.h"

namespace stocktitans {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using stockcampaign::Read;
inline constexpr stockcampaign::Mission level{
    "SC2_CA_U04","UEF","uul0001","<LOC SCENARIO_0456>",5,47,5409,1,0,0,0
};

struct Operation : stockcampaign::CampaignOrders {
    explicit Operation(stocktutorial::Orders& controls):CampaignOrders{controls,"titans"} {}
    bool Goal(const char* title,const char* status,const char* progress=nullptr) const {
        for (const auto& item:view.objectives.items)
            if (item && item->title.find(title)==0)
                return item->complete==status && (!progress || item->progress==progress);
        return false;
    }
    void WaitGoal(const char* title,const char* status,int ticks) {
        for (int t=0;t<ticks && !Goal(title,status);++t) actions.step();
        if (!Goal(title,status)) throw std::runtime_error(std::string("Titans of Industry missing ")+title+" "+status);
    }
    void Opening() {
        MauiEvent mouse;
        mouse.type=MET_MouseEnter;
        mouse.x=640;
        mouse.y=360;
        actions.viewport.HandleEvent(mouse);
        actions.Wait(12);
        auto& camera=actions.Camera();
        auto& unit=actions.commander;
        const auto area=camera.playable;
        std::printf("titans handoff at %.3f %.3f camera %.1f %.1f distance %.1f area %d %d %d %d\n",
                    unit.mPosition.x,unit.mPosition.z,camera.Focus().x,camera.Focus().z,camera.Distance(),
                    area.x0,area.y0,area.x1,area.y1);
        Require(!camera.IsNISMode() && area.x0==128 && area.y0==92 && area.x1==904 && area.y1==912 &&
                std::abs(camera.Distance()-150)<.1f && std::abs(camera.Focus().x-unit.mPosition.x)<.2f &&
                std::abs(camera.Focus().z-unit.mPosition.z)<.2f,"Titans of Industry initial camera");
        Require(Ready("uul0001")==1 && Ready("uul0002")==2 && Ready("uub0002")==2 &&
                Ready("uub0701")==4 && Ready("uub0702")==1 && Ready("uub0301")==1 &&
                Ready("uua0101")==10 && Ready("uua0102")==4 && Ready("uua0103")==12,
                "Titans of Industry starting forces");
        Require(Goal(level.objective,"incomplete","(0/1)") &&
                Goal("<LOC SCENARIO_0458>","incomplete","(0/2)"),"Titans of Industry starting objectives");
        Script(view.L,"assert(not playerSync.inactive and not playerSync.locked and not playerSync.nis)");
        Script(S,R"lua(
            assert(ScenarioInfo.PartNumber==1 and not ScenarioInfo.Options.NoNIS)
            assert(not ScenarioInfo.PLAYER_CDR:IsUnitState('Attached'))
            assert(ScenarioInfo.M1_obj10.Active and ScenarioInfo.S1_obj10.Active)
            assert(not ScenarioInfo.SE_Gantry_Friendly and not ScenarioInfo.NW_Gantry_Friendly)
        )lua");
        for (auto* field:actions.Own("uub0002")) {
            actions.Select(*field);
            for (int i=0;i<4;++i) production.Queue(*field,"uua0101");
        }
        // Intercept the two Fatboys on the southern road. Keep the first
        // group outside Bravo until the stock objective is assigned.
        Deploy("uua0101",452,817);
        Deploy("uua0103",452,817);
        actions.Wait(1040);
        Script(S,R"lua(
            assert(ScenarioInfo.InitialFatboysKilled and ScenarioInfo.S1_obj10.Complete)
            assert(ScenarioInfo.P1_SEFatboy01:IsDead() and ScenarioInfo.P1_SEFatboy02:IsDead())
            assert(ScenarioInfo.S4_obj10.Active and ScenarioInfo.ResearchData.ObjectiveUnlock[1]=='UAP_SHIELDS')
        )lua");
        Require(Goal("<LOC SCENARIO_0460>","incomplete") && Goal("<LOC SCENARIO_0464>","incomplete","(0/1)"),
                "Titans of Industry Bravo and shields");
        Buy("UAB_VETERANCYEXPERIENCERATE",2);
        Buy("UAB_HEALTH",4);
        Buy("UAP_SHIELDS",6);
        Buy("UAU_GUNSHIP",3);
        Require(Goal("<LOC SCENARIO_0458>","complete","(2/2)") &&
                Goal("<LOC SCENARIO_0464>","complete","(1/1)"),"Titans of Industry first goals");
        std::printf("titans Big and Deadly (2/2) and Research Technology (1/1) tick %d\n",view.sim.mTick);
        Reinforce();
    }
    void Reinforce() {
        auto fields=actions.Own("uub0002");
        Require(fields.size()==2,"Titans of Industry airfields");
        Focus(fields.front()->mPosition);
        for (auto* field:fields) {
            actions.Select(*field);
            for (int i=0;i<12;++i) production.Queue(*field,"uua0103");
            for (int i=0;i<4;++i) production.Queue(*field,"uua0101");
            for (int i=0;i<16;++i) production.Queue(*field,"uua0103");
        }
    }

    // GantryCaptureThread transfers six buildings one at a time. It rolls
    // them back if the attackers leave or a defender re-enters the area.
    void VerifyGantry(bool southeast) {
        const char* item=southeast?"<LOC SCENARIO_0460>":"<LOC SCENARIO_0462>";
        Require(Goal(item,"complete"),"Titans of Industry capture status");
        auto expr=std::string("local group=ScenarioInfo.")+(southeast?"SE":"NW")+"_Gantry_Buildings\n"+R"lua(
            local count=0
            for _,v in group do
                assert(v.army==ScenarioInfo.ARMY_EXPALLY)
                assert(v.unit and not v.unit:IsDead() and v.unit:GetArmy()==ScenarioInfo.ARMY_EXPALLY)
                count=count+1
            end
            assert(count==6)
        )lua";
        Script(S,expr.c_str());
        Script(S,southeast?
            "assert(ScenarioInfo.SE_Gantry_Friendly and ScenarioInfo.SECaptureObjectiveComplete and ScenarioInfo.S2_obj10.Complete)":
            "assert(ScenarioInfo.NW_Gantry_Friendly and ScenarioInfo.NWFatboySequenceEnabled and ScenarioInfo.S3_obj10.Complete)");
        std::printf("titans %s six buildings transferred tick %d\n",southeast?"Bravo":"Charlie",view.sim.mTick);
    }
    // Both sides use UEF blueprints. Only target visible defenders from
    // Coleman's army inside the scenario's named capture rectangles.
    bool Defender(bool southeast) {
        if (view.orders.Selected().empty()) return false;
        std::vector<EntId> targets;
        for (auto& entry:view.orders.entities) {
            auto* unit=dynamic_cast<UserUnit*>(entry.second);
            if (!unit || unit->mDead || !unit->mBlueprint || ((unit->mId.value>>20)&255u)!=1) continue;
            const auto id=unit->mBlueprint->mBlueprintId;
            if (id!="uul0105" && id!="uul0101") continue;
            const auto p=unit->mPosition;
            const bool inside=southeast?
                (p.x>=495.5f && p.x<=593.5f && p.z>=770.5f && p.z<=869.5f):
                (p.x>=260.5f && p.x<=361.5f && p.z>=156.5f && p.z<=253.5f);
            if (inside) targets.push_back(unit->mId);
        }
        std::sort(targets.begin(),targets.end(),[](EntId a,EntId b){return a.value<b.value;});
        for (auto id:targets) {
            auto* unit=view.receiver.FindUnit(id);
            if (!unit || unit->mDead) continue;
            actions.Aim(unit->mPosition);
            unit=view.receiver.FindUnit(id);
            if (!unit || unit->mDead || view.orders.Selected().empty()) continue;
            auto pos=unit->mPosition;
            const auto& cursor=Hover(actions.Camera().Project(pos));
            if (!cursor.valid || cursor.target.Get()!=unit) continue;
            std::printf("titans %s defender %s %.1f %.1f tick %d\n",
                        southeast?"Bravo":"Charlie",unit->mBlueprint->mBlueprintId.c_str(),pos.x,pos.z,view.sim.mTick);
            actions.RightClick(pos,RULEUCC_Attack);
            return true;
        }
        return false;
    }
    void Assault(bool southeast) {
        const char* goal=southeast?"<LOC SCENARIO_0460>":"<LOC SCENARIO_0462>";
        WaitGoal(goal,"incomplete",2000);
        const float x=southeast?530:323,z=southeast?795:209;
        Deploy("uua0101",x,z);
        if (southeast) {
            Deploy("uua0102",x,z);
            Defender(true);
        }
        Deploy("uua0103",x,z);
        for (int i=0;i<340 && !Goal(goal,"complete");++i) {
            actions.Wait(10);
            if (i%18==0 && !actions.Camera().IsNISMode()) Defender(southeast);
        }
        VerifyGantry(southeast);
    }
    void Bravo() { Assault(true); }
    void Charlie() { Assault(false); }
    void Expand() {
        auto& commander=actions.commander;
        Focus(commander.mPosition);
        actions.Select(commander);
        production.Place(commander,"uub0801",{235,0,701});
    }
    void Train(const char* id,int cost) {
        auto check=std::string("return ArmyBrains[1]:GetEconomyStored('RESEARCH')>=")+std::to_string(cost)+" and 'yes' or 'no'";
        if (Read(S,check)=="yes") Buy(id,cost);
    }
    void Intercept(bool capture) {
        if (capture) Charlie();
        Expand();
        if (!capture) WaitGoal("<LOC SCENARIO_0462>","incomplete",2200);
        if (capture) {
            Deploy("uua0103",261,525);
        } else {
            Gather("uua0101",258,594);
            Gather("uua0103",261,584);
        }
        for (int i=0;i<330;++i) {
            actions.Wait(10);
            if (i%15==0 && !actions.Camera().IsNISMode()) AttackContact("uux0101",3,capture?275:522,capture?920:760);
        }
        Require(Ready("uub0801") && Ready("uub0002"),"Titans of Industry base defense");
        std::printf("titans home defense %d airfields tick %d\n",Ready("uub0002"),view.sim.mTick);
    }
    void Gather(const char* id,float x,float z) {
        Require(Ready(id)>0,"Titans of Industry group");
        for (int i=0;i<8 && actions.Camera().Distance()>450;++i) actions.Wheel(1);
        auto group=actions.Own(id);
        Require(!group.empty(),"Titans of Industry flight");
        Focus(group.front()->mPosition);
        for (int i=0;i<9 && actions.Camera().Distance()<800;++i) actions.Wheel(-1);
        SelectGroup(id);
        MoveSelected(id,x,z);
    }
    int NearFlight(const char* id,float x,float z,float radius) {
        int n=0;
        for (auto* u:actions.Own(id))
            if (!u->mBeingBuilt && std::hypot(u->mPosition.x-x,u->mPosition.z-z)<radius) ++n;
        return n;
    }

    // The two wings have different airspeeds. Wait for the gunships to
    // reach the northern route before sending the escort into the base.
    void Muster() {
        Gather("uua0101",458,225);
        Gather("uua0103",466,229);
        auto force=view.orders.Selected().size();
        int close=0;
        for (int i=0;i<122;++i) {
            actions.Wait(10);
            close=NearFlight("uua0103",466,229,72);
            if (close>=int(force)*8/10) break;
        }
        Require(force>=30 && close>=int(force)*8/10,"Titans of Industry northern rendezvous");
        std::printf("titans northern flight %d of %zu tick %d\n",close,force,view.sim.mTick);
        // Keep the selected flight together. Double clicking again
        // here loses the ships that have yet to enter the view.
        Require(view.orders.Selected().size()>=30,"titans northern survivors");
        MoveSelected("uua0103",722,153);
        for (int i=0;i<45;++i) {
            actions.Wait(10);
            if (NearFlight("uua0103",709,152,72)>15 || view.orders.Selected().empty()) break;
        }
        Focus({751,view.sim.mMap->SurfaceHeight(751,220),220});
        if (!AttackContact("uul0001",1,110,372,1.8f) && !view.orders.Selected().empty()) MoveSelected("uua0103",761,225);
    }
    void Coleman() {
        Muster();
        int next=0;
        for (int i=0;i<270;++i) {
            actions.Wait(10);
            if (Goal("<LOC SCENARIO_0456>","complete") ||
                Read(S,"return ScenarioInfo.VictoryNISBeginning and 'yes' or 'no'")=="yes") break;
            if (i>=next && !actions.Camera().IsNISMode() && AttackContact("uul0001",1,110,372,1.8f)) next=i+15;
        }
        Script(S,"assert(ScenarioInfo.VictoryNISBeginning)");
        std::printf("titans Cool Off Coleman tick %d\n",view.sim.mTick);
    }
    void Result(stocktutorial::Completion& completion,const stocktutorial::Click& click,bool capture) {
        auto& host=completion.host;
        for (int i=0;i<2100 && !host.dialog.IsOpen();++i) actions.step();
        Script(S,"assert(ScenarioInfo.OpEnded and ScenarioInfo.OpVictorious and ScenarioInfo.VictoryNISBeginning)");
        Script(view.L,R"lua(
            local result=playerSync.operation
            assert(result and result.success and result.opKey=='SC2_CA_U04')
            assert(result.campaignID=='UEF' and result.difficulty==2 and result.allPrimary)
        )lua");
        // ScenarioGameCleanup.Victory sets allSecondary on either route.
        // Compare individual titles as well. The two takeover goals must stay
        // unchecked when the hidden objective is earned.
        Script(view.L,R"lua(
            local x=playerSync.operation
            local y=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign').UEF.SC2_CA_U04
            assert(x.allSecondary and y.success and y.allPrimary and y.allSecondary)
            assert(y[2].allPrimary and y[2].allSecondary and y[2].ScoreSummary)
            assert(table.getsize(x.completedObjectives)==table.getsize(y.completedObjectives))
            for _,title in x.completedObjectives do assert(table.find(y.completedObjectives,title)) end
        )lua");
        Script(view.L,capture?"assert(table.getsize(playerSync.operation.completedObjectives)==5)":
                              "assert(table.getsize(playerSync.operation.completedObjectives)==4)");
        Require(Goal("<LOC SCENARIO_0456>","complete","(1/1)") &&
                Goal("<LOC SCENARIO_0458>","complete","(2/2)") &&
                Goal("<LOC SCENARIO_0464>","complete","(1/1)"),"Titans of Industry common objectives");
        Require(view.objectives.items.size()==(capture?5u:6u) &&
                Goal("<LOC SCENARIO_0460>","complete")==capture &&
                Goal("<LOC SCENARIO_0462>","complete")==capture &&
                Goal("<LOC SCENARIO_0466>","complete")!=capture,"Titans of Industry route objectives");
        if (capture) {
            Script(S,"assert(ScenarioInfo.S2_obj10.Complete and ScenarioInfo.S3_obj10.Complete and not ScenarioInfo.H1_obj10)");
        } else {
            Script(S,R"lua(
                assert(ScenarioInfo.H1_obj10.Complete and not ScenarioInfo.SECaptureObjectiveComplete)
                assert(not ScenarioInfo.S2_obj10.Complete and not ScenarioInfo.S3_obj10.Complete)
            )lua");
            std::puts("titans Brutal Conqueror earned without either capture");
        }
        std::printf("titans profile allSecondary true completed %u of %zu\n",capture?5u:4u,view.objectives.items.size());
        Require(host.dialog.IsOpen() && host.dialog.Current(),"Titans of Industry result dialog");
        auto* message=host.dialog.Current()->Find("t_dialog");
        Require(message && message->style.text=="Operation completed","Titans of Industry result message");
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=completion.results.summary;
        Require(summary.active && summary.scene && summary.operation=="SC2_CA_U04","Titans of Industry result screen");
        auto* banner=summary.scene->Find("op_completed");
        Require(banner && banner->visible,"Titans of Industry victory banner");
        for (unsigned i=1;i<=6;++i) {
            const auto n=std::to_string(i);
            auto* group=summary.scene->Find(("g_obj_"+n).c_str());
            const bool active=i<=view.objectives.items.size();
            Require(group && group->visible==active,"Titans of Industry summary row");
            if (!active) continue;
            const bool complete=view.objectives.items[i-1]->complete=="complete";
            auto* check=summary.scene->Find(("obj_"+n+"_check").c_str());
            Require(check && check->visible==complete,"Titans of Industry summary check mark");
        }
        std::string next;
        Require(summary.NextOperation(next) && next=="SC2_CA_U05","Titans of Industry next operation");
        click(*summary.scene,"btn_nextop");
        stockplay::SessionChange change;
        Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Campaign &&
                change.file==next && !change.skipNIS && !host.prefs.HasFile(),"Titans of Industry next request");
        completion.results.Shutdown();
        auto& catalog=host.catalog;
        catalog.Activate(true);
        Require(catalog.menu && catalog.menu->visible,"Titans of Industry campaign catalog");
        auto* unlocked=catalog.menu->Find("progress_sc2_ca_u05");
        auto* later=catalog.menu->Find("progress_sc2_ca_u06");
        Require(catalog.operation=="SC2_CA_U05" && catalog.completed.count("SC2_CA_U05") &&
                !catalog.completed.count("SC2_CA_U06") && unlocked && unlocked->enabled && later && !later->enabled,
                "Titans of Industry U05 availability");
        catalog.Shutdown();
        std::printf("titans victory SC2_CA_U04 %s goals %zu unlocked SC2_CA_U05 tick %d\n",
                    capture?"captured":"brutal",view.objectives.items.size(),view.sim.mTick);
    }
    void Finish(stockcampaign::LaunchHost& host,const stocktutorial::Click& click,bool capture) {
        stocktutorial::Completion completion(host,production);
        Buy("UAB_BUILDCOST",3);
        if (capture) Buy("UAB_BUILDTIME",3);
        Intercept(capture);
        if (!capture) Buy("UAB_BUILDTIME",3);
        Buy("UAB_TRAINING1",3);
        for (int i=0;i<480 && Ready("uua0103")<48 && Ready("uub0002")>0;++i) actions.Wait(10);
        Train("UAB_TRAINING2",4);
        Train("UAB_TRAINING3",5);
        Train("UAB_TRAINING4",6);
        Coleman();
        Result(completion,click,capture);
    }
};
} // namespace stocktitans
