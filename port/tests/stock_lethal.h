#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct Lethal : Pilot {
    explicit Lethal(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"lethal") {}
    static constexpr Mission mission{"SC2_CA_I02","Illuminate","uil0001","<LOC SCENARIO_0238>",3,42,598,1,0,0,0};
    static constexpr auto acu="uil0001",engineer="uil0002",airfield="uib0002",gunship="uia0103";

    void Extract(const char* builder,unsigned n,const char* name) {
        Build(builder,n,"uib0701",Deposit(name));
    }
    void Landing() {
        Goal("<LOC SCENARIO_0238>","incomplete","(0/45)");
        Aim(acu);
        Build(acu,0,airfield,{506,0,732});
        Build(engineer,0,"uib0801",{489,0,720});
        Build(engineer,1,"uib0702",{528,0,727});
        Buy("IAB_BUILDCOST",1);
        Buy("IAB_DAMAGE",3);
        Await(airfield,1,940);
        Await("uib0801",1,550);
        AwaitGoals(3,2310);
        Goal("<LOC SCENARIO_0238>","complete","(45/45)");
        Goal("<LOC SCENARIO_0240>","incomplete","(0/6)");
        Goal("<LOC SCENARIO_0244>","incomplete","(0/1)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.PartNumber==2 and i.M1_obj10.Complete and not i.M2_obj10.Complete)
            assert(table.getn(i.P1_ObjectiveUnits)==45 and table.getn(i.P2_ObjectiveUnits)==6)
            for _,u in i.P1_ObjectiveUnits do assert(u:IsDead()) end
            for _,u in i.P2_ObjectiveUnits do assert(not u:IsDead()) end
            assert(i.AssaultBlock:GetUnitId()=='uix0101' and not i.AssaultBlock:IsDead())
        )lua");
        std::printf("lethal repelled 45 attackers, six factories marked tick %d\n",view.sim.mTick);
    }
    void Defend() {
        Buy("IAU_GUNSHIP",3);
        Buy("IAB_TRAINING1",3);
        Buy("IAB_TRAINING2",4);
        Deploy("uil0104",512,659,true);
        Deploy("uil0101",512,651,true);
        Deploy("uil0103",515,666,true);
        Aim(acu);
        Build(acu,0,"uib0101",{512,0,678});
        Extract(engineer,0,"Mass 02");
        Extract(engineer,1,"Mass 12");
        actions.Wait(500);
        Aim(acu);
        Extract(acu,0,"Mass 01");
        Build(engineer,0,"uib0102",{505,0,671});
        Build(engineer,1,"uib0102",{521,0,676});
        Produce(airfield,0,{{gunship,15}});
        actions.Wait(660);
        Aim(engineer);
        Build(engineer,0,airfield,{488,0,728});
        Buy("ILB_RANGE",2);
        Buy("ILB_BUILDCOST",1);
        Buy("ILB_DAMAGE",4);
        Await(airfield,2,1000);
        Produce(airfield,1,{{gunship,15}});
        Send(gunship,512,668);
        actions.Wait(2400);
        Buy("ILB_BUILDTIME",2);
        Buy("ILB_VETERANCYRATE",4);
        Send(gunship,512,659);
        Aim(engineer);
        Extract(engineer,0,"Mass 12");
        actions.Wait(1500);
        Group(gunship);
        Require(AttackContact("uix0101",1,0,0,3.5f),"lethal assault block contact");
        actions.Wait(920);
        Buy("ILU_ARMORENHANCER",6);
        Goal("<LOC SCENARIO_0244>","complete","(1/1)");
        Script(S,"assert(ScenarioInfo.AssaultBlock:IsDead() and ScenarioInfo.S1_obj10.Complete)");
        std::printf("lethal Urchinow destroyed and Bodaboom researched tick %d\n",view.sim.mTick);
    }
    void Factories() {
        Aim(acu);
        Build(acu,0,"uib0102",{506,0,680});
        Aim(engineer);
        Extract(engineer,0,"Mass 12");
        actions.Wait(600);
        Aim(acu);
        Extract(acu,0,"Mass 01");
        Produce(airfield,0,{{"uia0104",11},{gunship,15}});
        Produce(airfield,1,{{gunship,30}});
        actions.Wait(4080);
        Await(gunship,55,5600);
        Require(Send("uia0104",512,386)>=10 && Send(gunship,512,351)>=55,"lethal air group");
        actions.Wait(392);
        Require(Attack("uib0002",1,7)>0,"lethal air factory attack");
        Require(Attack("uib0001",1,7)>0,"lethal land factory attack");
    }
    void End() {
        Goal("<LOC SCENARIO_0240>","complete","(6/6)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M2_obj10.Complete and not i.P2_Colossus:IsDead())
            for _,u in i.P2_ObjectiveUnits do assert(u:IsDead()) end
        )lua");
        std::printf("lethal both airfields and all four land factories down tick %d\n",view.sim.mTick);
        // The strike group still over the factory complex can intercept
        // the Colossus before it reaches the commander's end of the bridge.
        actions.Wait(300);
        Goal("<LOC SCENARIO_0242>","incomplete","(0/1)");
        Require(Attack("uix0111",1,4)>0,"lethal Colossus contact");
        // Crossing 70% health hands the enemy structures to the player.
        Require(Ready("uib0102")>=40 && Ready("uib0701")>=8,"lethal base transfer");
        std::printf("lethal transferred %d air defense towers and %d extractors tick %d\n",
                    Ready("uib0102"),Ready("uib0701"),view.sim.mTick);
        for (int i=0;i<1500 && !completion.host.dialog.IsOpen();++i) actions.step();
        Goal("<LOC SCENARIO_0242>","complete","(1/1)");
        Script(S,"assert(ScenarioInfo.M2_obj20.Complete)");
        Victory(mission.id,"SC2_CA_I03");
    }
    void Run() {
        Landing();
        Defend();
        Factories();
        End();
    }
};
} // namespace stockcampaign
