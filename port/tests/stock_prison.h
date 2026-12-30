#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct Prison : Pilot {
    explicit Prison(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"prison") {}
    static constexpr Mission mission{"SC2_CA_I03","Illuminate","uil0001","<LOC SCENARIO_0251>",4,26,299,1,0,0,0};
    static constexpr auto acu="uil0001",engineer="uil0002",airfield="uib0002",gunship="uia0103";

    void Defend() {
        Goal("<LOC SCENARIO_0251>","incomplete","(0/1)");
        Aim(acu);
        Build(acu,0,"uib0102",{433,0,571});
        Build(engineer,0,"uib0701",Deposit("Mass 00"));
        Build(engineer,1,"uib0102",{411,0,574});
        Buy("ICB_INTEL",2);
        Buy("ICB_ENERGYINCOME",3);
        Buy("ICB_MASSINCOME",4);
        Buy("IAB_BUILDCOST",1);
        Buy("IAB_DAMAGE",3);
        Await("uib0102",2,650);
        // The operation does not enable its new technologies until the
        // research dialogue finishes and the secondary objective appears.
        AwaitGoals(2,305);
        Goal("<LOC SCENARIO_0255>","incomplete","(0/1)");
        Aim(acu);
        Build(acu,0,airfield,{407,0,590});
        Build(engineer,0,"uib0701",Deposit("Mass 01"));
        Build(engineer,1,"uib0702",{424,0,582});
        actions.Wait(680);
        Aim(acu);
        Build(acu,0,"uib0101",{444,0,568});
        Produce(airfield,0,{{"uia0104",6}});
        actions.Wait(800);
        Aim(acu);
        Build(acu,0,"uib0801",{421,0,579});
        actions.Wait(640);
    }
    void Research() {
        Buy("IAU_GUNSHIP",3);
        Produce(airfield,0,{{gunship,22}});
        Buy("IAB_TRAINING1",3);
        Aim(acu);
        Build(acu,0,"uib0801",{435,0,575});
        Build(engineer,0,airfield,{430,0,599});
        actions.Wait(988);
        Produce(airfield,1,{{gunship,40}});
        Aim(acu);
        Build(acu,0,"uib0801",{410,0,563});
        Aim(engineer);
        Build(engineer,0,"uib0701",Deposit("Mass 00"));
        Buy("IAB_TRAINING2",4);
        Buy("IAB_TRAINING3",5);
        actions.Wait(1560);
        Buy("ILB_BUILDCOST",1);
        Buy("ILB_BUILDTIME",2);
        Buy("ILB_VETERANCYRATE",4);
        Buy("ILU_ARMORENHANCER",6);
        Buy("ILB_REGENERATION",3);
        Buy("ILP_ANTIMATTERCHROME",5);
        Buy("ILB_CHROMEHEALTH",3);
        Buy("ILA_TELEPORT",8);
        Goal("<LOC SCENARIO_0255>","complete","(1/1)");
        std::printf("prison teleport researched tick %d\n",view.sim.mTick);
    }
    void AirCover() {
        Produce(airfield,0,{{"uia0104",11},{gunship,29}});
        Produce(airfield,1,{{gunship,42}});
        Aim(acu);
        Build(acu,0,airfield,{447,0,596});
        Buy("IBA_PDHUNKER",1);
        Buy("IBU_SHIELDGENERATOR",5);
        Aim(engineer);
        Build(engineer,0,"uib0202",{428,0,571},Page::Advanced);
        Await(airfield,3,1225);
        Produce(airfield,2,{{gunship,33}});
        actions.Wait(3740);
        Await(gunship,80,7000);
        Require(Send("uia0104",361,417)>=10 && Send(gunship,354,391)>=80,"prison strike force");
        actions.Wait(300);
        Require(AttackContact("uub0202",1,370,390,3.5f),"prison north shield");
        actions.Wait(280);
        Goal("<LOC SCENARIO_0257>","incomplete","(1/2)");
        MoveSelected(gunship,400,512,true);
        actions.Wait(299);
        MoveSelected(gunship,618,648,true);
        actions.Wait(492);
        // The group can also eliminate the southern shield en route.
        AttackContact("uub0202",1,632,672,3.5f);
        actions.Wait(470);
        Goal("<LOC SCENARIO_0257>","complete","(2/2)");
        std::printf("prison both shield outposts down tick %d\n",view.sim.mTick);
    }
    void Gates() {
        MoveSelected(gunship,625,459,true);
        actions.Wait(358);
        Require(Attack("scb2304",1,5)>0,"prison gate control attack");
        // Both gate controls can fall during the first attack. Avoid
        // ordering another pass over their wrecks after that happens.
        if (Read(S,"return tostring(ScenarioInfo.S1_obj10 and ScenarioInfo.S1_obj10.Complete)")!="true") {
            MoveSelected(gunship,586,411,true);
            Attack("scb2304",1,6);
        }
        Goal("<LOC SCENARIO_0253>","complete","(2/2)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.S1_obj10.Complete and i.S2_obj10.Complete and i.S3_obj10.Complete)
            for _,u in i.GateControlUnits do assert(u:IsDead()) end
            for _,u in i.ShieldOutpostUnits do assert(u:IsDead()) end
            assert(not i.P1_ENEM01_Prison:IsDead())
        )lua");
        std::printf("prison both gate controls down tick %d\n",view.sim.mTick);
        Attack("uub0102",1,18);
        Send(gunship,595,409);
        actions.Wait(502);
        Attack("uub0101",1,14);
        actions.Wait(1310);
    }
    void Rescue() {
        Buy("ICA_TELEPORT",6);
        Buy("ICB_TELEPORTDISTANCE",3);
        Send("uil0101",612,427);
        Command(acu,0,490,524);
        actions.Wait(88);
        auto p=Unit(acu).mPosition;
        Require(std::hypot(p.x-490,p.z-524)<2,"prison commander's teleport");
        std::printf("prison commander landed %.1f %.1f tick %d\n",p.x,p.z,view.sim.mTick);
        Command(acu,0,626,397,"scb2303");
        for (int n=0;n<2200 && !Ready("scb2303") && !completion.host.dialog.IsOpen();++n) actions.step();
        Require(Ready("scb2303")==1,"prison ownership");
        std::printf("prison captured by player tick %d\n",view.sim.mTick);
        for (int n=0;n<1800 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0251>","complete","(1/1)");
        Script(S,"assert(ScenarioInfo.M1_obj10.Complete)");
        Victory(mission.id,"SC2_CA_I04");
    }
    void Run() {
        Defend();
        Research();
        AirCover();
        Gates();
        Rescue();
    }
};
} // namespace stockcampaign
