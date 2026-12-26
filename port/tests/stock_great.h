#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct GreatLeap : Pilot {
    explicit GreatLeap(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"great") {}
    static constexpr Mission mission{"SC2_CA_C03","Cybran","ucl0001","<LOC SCENARIO_0179>",6,26,225,1,0,0,0};
    static constexpr bool openingProgress=false;
    static constexpr auto acu="ucl0001",engineer="ucl0002",airfield="ucb0002",gunship="uca0103",fighter="uca0104";

    void Opening() {
        Goal("<LOC SCENARIO_0179>","incomplete","");
        Send(gunship,399,584);
        Aim(acu);
        Build(acu,0,airfield,{286,0,664});
        Build(engineer,0,"ucb0701",Deposit("Mass 04"));
        Build(engineer,1,"ucb0701",Deposit("Mass 03"));
        Buy("CAB_REGENERATION",2);
        Buy("CAB_AGILEFLIGHT",2);
        Buy("CAU_GUNSHIP",3);
        Buy("CAB_TRAINING1",3);
        Await(airfield,1,560);
        Produce(airfield,0,{{gunship,32},{fighter,12}});
        Aim(acu);
        Build(acu,0,"ucb0801",{273,0,644});
        Build(engineer,0,"ucb0701",Deposit("Mass 10"));
        Build(engineer,1,"ucb0701",Deposit("Mass 05"));
        actions.Wait(385);
        Aim(acu);
        Build(acu,0,"ucb0702",{268,0,663});
        Build(engineer,0,"ucb0702",{254,0,659});
        Build(engineer,1,"ucb0801",{289,0,639});
        Buy("CAB_TRAINING2",4);
        Send(gunship,397,580);
        Aim(acu);
        Build(engineer,0,"ucb0701",Deposit("Mass 10"));
        Build(engineer,1,"ucb0701",Deposit("Mass 05"));
        Send(acu,383,587);
        Send("ucl0103",407,578);
        Buy("CAB_TRAINING3",5);
        Send(gunship,398,561);
        Aim(acu);
        Build(acu,0,airfield,{297,0,679});
        Buy("CAB_HEALTH",4);
        Produce(airfield,1,{{gunship,51}});
        Send(gunship,465,567);
        Require(AttackContact("uix0101",2,0,0,3.5f),"Urchinow contact");
        actions.Wait(546);
        Goal("<LOC SCENARIO_0179>","complete","");
    }

    void HoldStation() {
        Buy("CAP_SHIELDS",7);
        actions.Wait(875);
        Send(gunship,423,575);
        Send(fighter,404,554);
        Aim(acu);
        Build(acu,0,"ucb0801",{280,0,641});
        Build(engineer,0,"ucb0801",{246,0,664});
        Build(engineer,1,"ucb0702",{274,0,661});
        Buy("CAU_TRANSPORT",3);
        Buy("CAU_GIANTTRANSPORT",7);
        Send(gunship,399,592);
        actions.Wait(372);
        Produce(airfield,0,{{fighter,16},{gunship,61}});
        Aim(acu);
        Build(acu,0,airfield,{257,0,627});
        actions.Wait(1156);
        Produce(airfield,2,{{gunship,43}});
        Send(gunship,466,563);
        Buy("CAB_RADAR",2);
        Buy("CAB_VISION",2);
        actions.Wait(1446);
        Send(gunship,456,615);
        Send(fighter,442,557);
        actions.Wait(1155);
        Send(gunship,484,551);
        actions.Wait(1110);
        Send(gunship,488,556);
        actions.Wait(1902);
        Send(gunship,418,590);
        Send(fighter,405,584);
        actions.Wait(951);
        Send(gunship,485,573);
        actions.Wait(855);
        Goal("<LOC SCENARIO_0185>","complete","(1/1)");
        Goal("<LOC SCENARIO_0608>","incomplete","");
    }

    void DefeatGuardian() {
        Send(fighter,494,558);
        // Send only the strike force. The next Urchinow wave reaches
        // the station during the dinosaur cinematic.
        Detachment(gunship,43,478,568,774,451);
        actions.Wait(295);
        Require(AttackContact("uil0001",2,0,0,3.5f),"Guardian contact");
        actions.Wait(276);
        Goal("<LOC SCENARIO_0181>","complete","(1/1)");
        actions.Wait(691);
        Goal("<LOC SCENARIO_0183>","incomplete","(0/1)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.P2_DinoSpawned and not i.P2_ALIEN01_Dinosaur:IsDead())
            assert(not i.ALLY01_Station:IsDead())
        )lua");
    }

    void StopDinosaur() {
        Send(gunship,628,510);
        actions.Wait(63);
        Require(AttackContact("scl3301",3,0,0,3.5f),"dinosaur contact");
        actions.Wait(428);
        Send(fighter,542,517);
        Require(AttackContact("scl3301",3,0,0,3.5f),"dinosaur contact");
        actions.Wait(680);

        Goal("<LOC SCENARIO_0183>","complete","(1/1)");
        Goal("<LOC SCENARIO_0608>","complete","");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and i.M2_obj10.Complete and i.M2_obj20.Complete)
            assert(i.S1_obj10.Complete and i.M3_obj10.Complete)
            assert(not i.ALLY01_Station:IsDead() and i.P2_ALIEN01_Dinosaur:IsDead())
        )lua");
        std::puts("great station defended through dinosaur attack");
    }

    void Run() {
        Opening();
        HoldStation();
        DefeatGuardian();
        StopDinosaur();
        Victory(mission.id,"SC2_CA_C04");
    }
};
} // namespace stockcampaign
