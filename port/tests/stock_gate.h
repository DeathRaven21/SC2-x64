#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct Gatekeeper : Pilot {
    explicit Gatekeeper(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"gate") {}
    static constexpr Mission mission{"SC2_CA_C04","Cybran","ucl0001","<LOC SCENARIO_0194>",4,18,383,1,0,0,0};
    static constexpr auto acu="ucl0001",engineer="ucl0002",airfield="ucb0002",gunship="uca0103",fighter="uca0104";

    void EstablishBase() {
        Goal("<LOC SCENARIO_0194>","incomplete","");
        Goal("<LOC SCENARIO_0192>","incomplete","(0/3)");
        Buy("CBB_BUILDTIME",2);
        Buy("CBB_BUILDCOST",2);
        Aim(acu);
        Build(acu,0,"ucb0101",{282,0,408});
        Build(engineer,0,"ucb0701",Deposit("Mass 00"));
        Build(engineer,1,"ucb0701",Deposit("Mass 01"));
        Build(engineer,2,"ucb0701",Deposit("Mass 12"));
        Build(engineer,3,"ucb0701",Deposit("Mass 09"));
        Buy("CAB_REGENERATION",2);
        Buy("CAB_AGILEFLIGHT",2);
        Buy("CAU_GUNSHIP",3);
        Await("ucb0101",1,610);
        Aim(acu);
        Build(acu,0,airfield,{246,0,426});
        Build(engineer,0,"ucb0702",{260,0,446});
        Build(engineer,1,"ucb0702",{231,0,406});
        Build(engineer,3,"ucb0101",{270,0,403});
        Buy("CBB_HEALTH",4);
        Await(airfield,1,880);
        Produce(airfield,0,{{gunship,47}});
        Aim(acu);
        Build(acu,0,"ucb0101",{278,0,438});
        Build(engineer,0,"ucb0801",{247,0,442});
        Build(engineer,1,"ucb0801",{231,0,423});
        actions.Wait(486);
        Aim(acu);
        Build(acu,0,"ucb0702",{261,0,436});
        Build(engineer,0,"ucb0702",{277,0,452});
        Build(engineer,1,"ucb0702",{231,0,437});
        Buy("CBU_SHIELDGENERATOR",5);
        Aim(acu);
        Build(acu,0,"ucb0202",{248,0,423},Page::Advanced);
        Build(engineer,0,"ucb0801",{242,0,452});
        Build(engineer,1,airfield,{244,0,408});
        Await("ucb0202",1,4800);
    }

    void Defend() {
        Send(gunship,267,457);
        Aim(engineer,2);
        Build(engineer,2,"ucb0101",{270,0,399});
        Await(airfield,2,1535);
        Produce(airfield,1,{{gunship,54}});
        Aim(acu);
        Build(acu,0,"ucb0202",{261,0,437},Page::Advanced);
        Send(gunship,266,441);
        Buy("CAB_DAMAGE",4);
        Send(gunship,281,412);
        Require(AttackContact("uix0101",1,385,433,3.5f),"Urchinow contact");
        actions.Wait(287);
        Send(gunship,267,439);
        Aim(acu);
        Aim(engineer);
        Build(engineer,0,"ucb0801",{227,0,430});
        Build(engineer,1,"ucb0702",{234,0,387});
        actions.Wait(940);
    }

    void Burkett() {
        Buy("CAB_RATEOFFIRE",4);
        Buy("CAB_TRAINING1",3);
        Aim(engineer);
        Build(engineer,0,"ucb0202",{259,0,413},Page::Advanced);
        Build(engineer,1,"ucb0801",{224,0,404});
        Send(gunship,276,417);
        actions.Wait(788);
        Buy("CAB_TRAINING2",4);
        Detachment(gunship,31,267,414,417,374);
        actions.Wait(99);
        Require(AttackContact("uil0001",1,326,394,3.5f),"Burkett contact");
        actions.Wait(378);
        Goal("<LOC SCENARIO_0192>","incomplete","(1/3)");
    }

    void Larson() {
        Buy("CAB_TRAINING3",5);
        Send(gunship,270,421);
        Aim(engineer,1);
        Build(engineer,1,"ucb0801",{224,0,412});
        actions.Wait(1298);
        Buy("CAB_TRAINING4",6);
        Produce(airfield,0,{{gunship,54}});
        Produce(airfield,1,{{gunship,39}});
        Send(gunship,265,411);
        actions.Wait(1125);
        Buy("CAB_HEALTH",4);
        Send(gunship,268,422);
        Buy("CAP_SHIELDS",7);
        Send(gunship,279,417);
        actions.Wait(1932);
        Buy("CAU_SOULRIPPERII",13);
        Send(gunship,278,423);
        actions.Wait(389);
        Goal("<LOC SCENARIO_0196>","complete","(1/1)");
        Detachment(gunship,37,269,415,691,362);
        actions.Wait(379);
        Require(AttackContact("uil0001",1,325,395,3.5f),"Larson contact");
        actions.Wait(306);
        Goal("<LOC SCENARIO_0192>","incomplete","(2/3)");
    }

    void Walker() {
        Aim(engineer,1);
        Build(engineer,1,airfield,{226,0,391});
        Aim(engineer);
        Build(engineer,0,"ucb0202",{246,0,438},Page::Advanced);
        Send(gunship,263,416);
        Await(airfield,3,1520);
        Produce(airfield,2,{{fighter,10},{gunship,20}});
        Buy("CAB_RADAR",2);
        Buy("CAB_VISION",2);
        Send(gunship,261,417);
        actions.Wait(2853);
        Send(gunship,728,168);
        actions.Wait(486);
        MoveSelected("patrol",820,241,true);
        actions.Wait(222);
        Require(Attack("uil0001",1,4)>0,"Walker contact");

        Goal("<LOC SCENARIO_0192>","complete","(3/3)");
        Goal("<LOC SCENARIO_0194>","complete","");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and i.M2_obj10.Complete and i.S1_obj10.Complete)
            assert(not i.ALLYUEF_CDR:IsDead() and not i.ALLYILL_CDR:IsDead())
            assert(i.ENEM01_CDR_Burkett:IsDead() and i.ENEM01_CDR_Larson:IsDead())
            assert(i.ENEM01_CDR_Walker:IsDead())
        )lua");
        std::puts("gate both allies survived and all three commanders fell");
    }

    void Run() {
        EstablishBase();
        Defend();
        Burkett();
        Larson();
        Walker();
        Victory(mission.id,"SC2_CA_C05");
    }
};
} // namespace stockcampaign
