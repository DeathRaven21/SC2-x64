#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct SurfaceTension : Pilot {
    explicit SurfaceTension(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"surface") {}
    static constexpr Mission mission{"SC2_CA_C05","Cybran","ucl0001","<LOC SCENARIO_0205>",2,20,58,1,0,0,0};
    static constexpr auto acu="ucl0001",engineer="ucl0002",airfield="ucb0002",gunship="uca0103",fighter="uca0104";

    void CoastalDefense() {
        Goal("<LOC SCENARIO_0205>","incomplete","(0/3)");
        Goal("<LOC SCENARIO_0203>","incomplete","(0/1)");
        Buy("CBB_BUILDTIME",2);
        Buy("CBB_BUILDCOST",2);
        Buy("CBB_HEALTH",4);
        Buy("CBU_SHIELDGENERATOR",5);
        Aim(acu);
        Build(acu,0,"ucb0202",{294,0,778},Page::Advanced);
        Build(engineer,0,"ucb0701",Deposit("Mass 07"));
        Build(engineer,1,"ucb0701",Deposit("Mass 01"));
        Buy("CAB_TRAINING1",3);
        Buy("CAB_TRAINING2",4);
        Await("ucb0202",1,800);
        Aim(engineer);
        Build(engineer,0,"ucb0102",{294,0,766});
        Build(engineer,1,"ucb0102",{303,0,790});
        actions.Wait(295);
        Aim(engineer);
        Build(engineer,0,"ucb0702",{283,0,770});
        Build(engineer,1,"ucb0702",{290,0,790});
        actions.Wait(604);
        Aim(engineer);
        Build(engineer,0,airfield,{282,0,780});
        Await(airfield,1,1030);
        Aim(acu);
        Build(acu,0,"ucb0202",{291,0,785},Page::Advanced);
        Produce(airfield,0,{{fighter,8}});
        Buy("CAB_TRAINING3",5);
        actions.Wait(817);
        Aim(engineer);
        Build(engineer,0,"ucb0701",Deposit("Mass 04"));
        Aim(engineer,1);
        Build(engineer,1,"ucb0701",Deposit("Mass 02"));
        actions.Wait(1604);
    }

    void Airfields() {
        Buy("CAB_REGENERATION",2);
        Aim(engineer);
        Build(engineer,0,"ucb0101",{303,0,771});
        Aim(engineer,1);
        Build(engineer,1,"ucb0101",{307,0,778});
        Send(fighter,331,760);
        Require(AttackContact("ucs0103",1,0,0,3.5f),"Salem contact");
        actions.Wait(514);
        Aim(engineer);
        Build(engineer,0,"ucb0801",{282,0,758});
        Aim(engineer,1);
        Build(engineer,1,"ucb0701",Deposit("Mass 02"));
        Buy("CAB_AGILEFLIGHT",2);
        Buy("CAU_GUNSHIP",3);
        Aim(engineer,1);
        Build(engineer,1,airfield,{277,0,792});
        Await(airfield,2,1550);
        Produce(airfield,1,{{gunship,57}});
        Produce(airfield,0,{{fighter,18},{gunship,57}});
        Aim(engineer);
        Build(engineer,0,"ucb0801",{289,0,753});
        Buy("CSB_SEAMOVESPEED",3);
        Buy("CSP_LANDWALKING",3);
        actions.Wait(424);
        Goal("<LOC SCENARIO_0207>","complete","(1/1)");
    }

    void Carriers() {
        Buy("CAB_HEALTH",4);
        Buy("CAP_SHIELDS",7);
        Send(gunship,296,765);
        Buy("CAB_DAMAGE",4);
        Buy("CAB_RATEOFFIRE",4);
        Send(gunship,331,781);
        actions.Wait(1151);
        Buy("CAB_TRAINING4",6);
        Send(gunship,320,775);
        actions.Wait(1580);
        // The first carrier went down during the destroyer raids.
        // Keep most of the gunships at home to intercept the next wave.
        Goal("<LOC SCENARIO_0205>","incomplete","(1/3)");
        Detachment(gunship,12,323,792,706,720);
        actions.Wait(369);
        Require(Attack("ucs0901",1,3)>0,"second carrier contact");
        Goal("<LOC SCENARIO_0205>","incomplete","(2/3)");
        MoveSelected("patrol",524,493,true);
        actions.Wait(259);
        Require(Attack("ucs0901",1,3)>0,"third carrier contact");
        Goal("<LOC SCENARIO_0205>","complete","(3/3)");
        Goal("<LOC SCENARIO_0203>","incomplete","(0/1)");
    }

    void Stockwell() {
        Buy("CAB_TRAINING5",7);
        Send(gunship,651,407);
        actions.Wait(472);
        Require(Attack("uil0001",1,5)>0,"Stockwell contact");

        Goal("<LOC SCENARIO_0203>","complete","(1/1)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and i.S1_obj10.Complete and i.S2_obj10.Complete)
            assert(i.P1_ENEM01_Carrier_01:IsDead() and i.P1_ENEM01_Carrier_02:IsDead())
            assert(i.P1_ENEM01_Carrier_03:IsDead() and i.ENEM01_CDR:IsDead())
        )lua");
        std::puts("surface all carriers and Stockwell defeated");
    }

    void Run() {
        CoastalDefense();
        Airfields();
        Carriers();
        Stockwell();
        Victory(mission.id,"SC2_CA_C06");
    }
};
} // namespace stockcampaign
