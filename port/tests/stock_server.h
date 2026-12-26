#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct Server : Pilot {
    explicit Server(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"server") {}
    static constexpr Mission mission{"SC2_CA_C02","Cybran","ucl0001","<LOC SCENARIO_0168>",3,14,1122,1,0,0,0};
    static constexpr auto acu="ucl0001",engineer="ucl0002";

    void Research() {
        Goal("<LOC SCENARIO_0168>","incomplete","(0/1)");
        Aim(acu);
        Build(acu,0,"ucb0801",{414,0,566});
        Build(engineer,0,"ucb0701",Deposit("Mass 01"));
        Build(engineer,1,"ucb0701",Deposit("Mass 05"));
        Await("ucb0801",1,560);
        Aim(acu);
        Build(acu,0,"ucb0101",{441,0,550});
        Build(engineer,0,"ucb0801",{403,0,569});
        Build(engineer,1,"ucb0801",{410,0,591});
        Buy("CCB_MOVESPEED",5);
        Buy("CCA_JUMPJETS",5);
        Aim(acu);
        Build(acu,0,"ucb0101",{450,0,552});
        Build(engineer,0,"ucb0101",{423,0,552});
        Build(engineer,1,"ucb0101",{445,0,577});
        Buy("CCB_HEALTH",5);
        Buy("CCB_JUMPJETDISTANCE",3);
        Goal("<LOC SCENARIO_0170>","incomplete","(0/2)");
    }

    void Jump(int x,int z,bool queued,int delay) {
        AbilityOrder(acu,0,float(x),float(z),Ability::Jump,nullptr,queued);
        actions.Wait(delay);
        auto p=Unit(acu).mPosition;
        std::printf("server jump %d %d queued %d at %.1f %.1f tick %d\n",
                    x,z,int(queued),p.x,p.z,view.sim.mTick);
    }

    void Run() {
        Research();
        // Cross the ridge with Ctrl+J. Two unsuitable destinations should
        // leave the commander in place with no pending jump.
        Jump(413,482,false,98);
        Jump(461,512,true,120);
        Jump(507,460,false,56);
        Jump(503,486,true,68);
        Jump(550,446,true,61);
        Jump(590,410,true,89);
        Script(S,R"lua(
            local p=ScenarioInfo.PLAYER_CDR:GetPosition()
            assert(p[1]>570 and p[1]<580 and p[3]>416 and p[3]<427)
        )lua");
        Command(acu,0,609,421,"scb3201");
        for (int n=0;n<1200 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0168>","complete","(1/1)");
        Goal("<LOC SCENARIO_0170>","incomplete","(0/2)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and not i.S1_obj10.Complete)
            assert(i.HiddenObj_EnemyCapturedUnit and not i.EnemyEngineerCaptured)
        )lua");
        Require(Ready("scb3201")==1,"captured core missing from player army");
        std::puts("server core captured, optional research unfinished");
        // ScenarioGameCleanup.Victory sets SecondariesComplete on every
        // win. The completed list and summary still omit research.
        Script(S,"assert(ScenarioInfo.SecondariesComplete)");
        Victory(mission.id,"SC2_CA_C03",true,1);
    }
};
} // namespace stockcampaign
