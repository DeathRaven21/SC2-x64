#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct Cliff : Pilot {
    explicit Cliff(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"cliff") {}
    static constexpr Mission mission{"SC2_CA_I05","Illuminate","uil0001","<LOC SCENARIO_0277>",4,26,245,1,0,0,0};
    static constexpr auto acu="uil0001",engineer="uil0002",airfield="uib0002";
    static constexpr auto fighter="uia0104",gunship="uia0103";

    void Temple() {
        Goal("<LOC SCENARIO_0277>","incomplete","(0/1)");
        Aim(acu);
        Build(acu,0,"uib0102",{397,0,702});
        Build(engineer,0,"uib0701",Deposit("Mass 11"));
        Build(engineer,1,"uib0701",Deposit("Mass 09"));
        Buy("ICB_INTEL",2);
        Buy("ICB_ENERGYINCOME",3);
        Buy("ICB_MASSINCOME",4);
        Await("uib0102",1,520);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 04"));
        Build(engineer,0,"uib0702",{383,0,727});
        Build(engineer,1,"uib0102",{410,0,736});
        actions.Wait(468);
        Buy("ILB_RANGE",2);
        Buy("ILU_ASSAULTBOT",3);
        Buy("ILU_AIRNOMO",8);
        Aim(acu);
        Build(acu,0,"uib0801",{422,0,716});
        Build(engineer,0,"uib0101",{380,0,716});
        Build(engineer,1,"uib0801",{399,0,734});
        actions.Wait(630);
        Command(engineer,0,369,685,"scb2502");
        Aim(acu);
        Build(acu,0,"uib0011",{433,0,728},Page::Experimental);
        Build(engineer,1,"uib0801",{409,0,751});
        actions.Wait(1092);
        Goal("<LOC SCENARIO_0281>","complete","(1/1)");
        Goal("<LOC SCENARIO_0283>","complete","(1/1)");
        Require(Ready("scb2502")==1,"cliff temple ownership");
        std::printf("cliff temple captured and Airnomo researched tick %d\n",view.sim.mTick);
    }
    void AirCover() {
        Produce("uib0011",0,{{"uix0103",3}});
        Aim(engineer);
        Build(engineer,0,"uib0702",{365,0,706});
        Aim(engineer,1);
        Build(engineer,1,"uib0801",{415,0,740});
        Aim(acu);
        Build(acu,0,airfield,{420,0,696});
        Buy("IAB_BUILDCOST",1);
        Buy("IAB_DAMAGE",3);
        Buy("IAU_GUNSHIP",3);
        Await(airfield,1,930);
        Produce(airfield,0,{{fighter,15},{gunship,26}});
        Aim(acu);
        Build(acu,0,"uib0801",{429,0,709});
        Aim(engineer);
        Build(engineer,0,"uib0801",{385,0,684});
        actions.Wait(1626);
        Buy("ICP_ANTIMATTERCHROME",7);
        Buy("ICA_TELEPORT",6);
        Buy("ICB_TELEPORTDISTANCE",3);
        Aim(acu);
        Build(acu,0,airfield,{439,0,703});
        Aim(engineer);
        Build(engineer,0,"uib0702",{384,0,731});
        Await(airfield,2,1315);
        Produce(airfield,1,{{fighter,8},{gunship,31}});
        Buy("ICB_TRAINING1",3);
        Buy("ICB_TRAINING2",4);
        Buy("ICB_TRAINING3",5);
        Buy("ICB_TRAINING4",6);
        Buy("ICB_TRAINING5",7);
    }
    void Mesa() {
        Deploy(acu,355,673,true);
        actions.Wait(305);
        Send(fighter,320,615);
        Send(gunship,315,616);
        actions.Wait(239);
        Command(acu,0,300,592);
        actions.Wait(648);
        Deploy(acu,291,572,true);
        actions.Wait(364);
        Goal("<LOC SCENARIO_0279>","incomplete","(0/4)");
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 00"));
        actions.Wait(318);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 02"));
        actions.Wait(326);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 01"));
        actions.Wait(350);
        // The opening air raid sometimes leaves the southern extractor in place.
        // Approach it with the ACU and clear the site before placing our own.
        const auto south=Deposit("Mass 14");
        Deploy(acu,south.x+3.f,south.z-8.f,true);
        actions.Wait(230);
        if (AttackContact("uib0701",1,south.z-1.f,south.z+1.f,3.f))
            actions.Wait(180);
        Aim(acu);
        Build(acu,0,"uib0701",south);
        actions.Wait(472);
        Goal("<LOC SCENARIO_0279>","complete","(4/4)");
        std::printf("cliff all four mesa extractors tick %d\n",view.sim.mTick);
    }
    void Return() {
        Buy("IAB_TRAINING1",3);
        Buy("IAB_TRAINING2",4);
        Buy("IAB_TRAINING3",5);
        Buy("IAB_TRAINING4",6);
        Buy("IAB_TRAINING5",7);
        Produce(airfield,0,{{fighter,25},{gunship,35}});
        Produce(airfield,1,{{gunship,28}});
        actions.Wait(2052);
        Command(acu,0,352,682);
        actions.Wait(138);
        Aim(acu);
        Build(acu,0,"uib0101",{372,0,704});
        Aim(engineer);
        Build(engineer,0,airfield,{424,0,751});
        Produce(airfield,0,{{gunship,39}});
        Produce(airfield,1,{{fighter,18},{gunship,38}});
        actions.Wait(1635);
    }
    void Center() {
        Produce(airfield,2,{{fighter,25},{gunship,24}});
        Aim(acu);
        Build(acu,0,airfield,{391,0,758});
        Aim(engineer);
        Build(engineer,0,"uib0702",{418,0,758});
        Await(airfield,4,1075);
        Produce(airfield,3,{{fighter,18},{gunship,39}});
        actions.Wait(7425);
        // Draw off the interceptors before committing the gunships.
        Require(Send(fighter,717,428)>30,"cliff fighter cover");
        Require(Send(gunship,693,462)>=100,"cliff assault group");
        actions.Wait(327);
        Require(AttackContact("scb2501",1,0,0,3.5f),"cliff center contact");
        for (int n=0;n<2200 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0277>","complete","(1/1)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and i.S1_obj10.Complete)
            assert(i.S2_obj10.Complete and i.S2_obj20.Complete)
        )lua");
        Victory(mission.id,"SC2_CA_I06");
    }
    void Run() {
        Temple();
        AirCover();
        Mesa();
        Return();
        Center();
    }
};
} // namespace stockcampaign
