#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct FinalCountdown : Pilot {
    explicit FinalCountdown(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"final") {}
    static constexpr Mission mission{"SC2_CA_C06","Cybran","ucl0001","<LOC SCENARIO_0216>",3,40,229,1,0,0,0};
    static constexpr auto acu="ucl0001",engineer="ucl0002",airfield="ucb0002",gunship="uca0103",fighter="uca0104";

    void Defend() {
        Goal("<LOC SCENARIO_0216>","incomplete","(0/4)");
        Goal("<LOC SCENARIO_0214>","incomplete","(0/1)");
        Buy("CBB_BUILDTIME",2);
        Buy("CBB_BUILDCOST",2);
        Buy("CBB_HEALTH",4);
        Buy("CBU_SHIELDGENERATOR",5);
        Aim(acu);
        Build(acu,0,"ucb0202",{245,0,773},Page::Advanced);
        Build(engineer,0,"ucb0701",Deposit("Mass 01"));
        Build(engineer,1,"ucb0701",Deposit("Mass 02"));
        Build(engineer,2,"ucb0701",Deposit("Mass 04"));
        Buy("CBB_TRAINING1",3);
        Buy("CBB_TRAINING2",4);
        Buy("CBA_POWERDETONATE",3);
        Await("ucb0202",1,950);
        Aim(engineer);
        Build(engineer,0,"ucb0101",{252,0,766});
        Build(engineer,1,"ucb0702",{243,0,797});
        Build(engineer,2,"ucb0702",{223,0,785});
        Buy("CBB_RATEOFFIRE",5);
        Aim(engineer);
        Build(engineer,0,"ucb0102",{247,0,782});
        Build(engineer,1,"ucb0701",Deposit("Mass 03"));
        Build(engineer,2,"ucb0701",Deposit("Mass 06"));
        Aim(acu);
        Build(acu,0,"ucb0202",{253,0,781},Page::Advanced);
        actions.Wait(1206);
        Aim(engineer);
        Build(engineer,0,"ucb0801",{239,0,762});
        Aim(engineer,2);
        Build(engineer,2,"ucb0801",{224,0,803});
        Aim(engineer,1);
        Build(engineer,1,"ucb0101",{265,0,775});
        actions.Wait(1192);
    }

    void Airfields() {
        Aim(engineer);
        Build(engineer,0,"ucb0101",{248,0,760});
        Build(engineer,1,"ucb0102",{260,0,786});
        Build(engineer,2,airfield,{233,0,793});
        Buy("CAB_REGENERATION",2);
        Buy("CAB_AGILEFLIGHT",2);
        Await(airfield,1,1590);
        Buy("CAU_GUNSHIP",3);
        Produce(airfield,0,{{fighter,12},{gunship,44}});
        Aim(engineer,2);
        Build(engineer,2,"ucb0202",{226,0,787},Page::Advanced);
        Aim(engineer,1);
        Build(engineer,1,"ucb0801",{234,0,817});
        Aim(engineer);
        Build(engineer,0,"ucb0101",{258,0,774});
        Buy("CBB_TRAINING3",5);
        Aim(engineer);
        Build(engineer,0,"ucb0101",{266,0,770});
        Build(engineer,1,airfield,{224,0,814});
        Build(engineer,2,"ucb0101",{235,0,771});
        Buy("CAB_TRAINING1",3);
        actions.Wait(755);
        Produce(airfield,1,{{gunship,58}});
        Aim(engineer);
        Build(engineer,0,"ucb0202",{257,0,763},Page::Advanced);
        Buy("CAB_TRAINING2",4);
        Buy("CAB_DAMAGE",4);
        Aim(engineer);
        Aim(engineer,2);
        Build(engineer,2,"ucb0702",{211,0,809});
        Aim(engineer,1);
        Build(engineer,1,"ucb0202",{232,0,805},Page::Advanced);
        Buy("CAB_RATEOFFIRE",4);
        Buy("CAB_TRAINING3",5);
        Aim(engineer);
        Build(engineer,0,"ucb0701",Deposit("Mass 01"));
        Aim(engineer,2);
        Build(engineer,2,"ucb0801",{210,0,786});
        Aim(engineer,1);
        Build(engineer,1,airfield,{207,0,797});
        Buy("CAB_HEALTH",4);
        Buy("CAP_SHIELDS",7);
        Produce(airfield,2,{{gunship,60}});
        Aim(engineer);
        Build(engineer,0,"ucb0801",{235,0,773});
        Aim(engineer,2);
        Build(engineer,2,"ucb0801",{208,0,815});
        Buy("CAB_TRAINING4",6);
        Buy("CAB_TRAINING5",7);
    }

    void WesternCoils() {
        Goal("<LOC SCENARIO_0218>","incomplete","(0/1)");
        Send(gunship,226,514);
        actions.Wait(240);
        Require(AttackContact("scb3601",2,494,529,3.5f),"southwest coil contact");
        actions.Wait(326);
        Goal("<LOC SCENARIO_0216>","incomplete","(1/4)");
        actions.Wait(312);
        Buy("CLB_REGENERATION",2);
        Buy("CLB_HYPERALLOYS",3);
        Buy("CLU_MEGALITHII",7);
        Send(gunship,258,347);
        actions.Wait(201);
        Require(AttackContact("scb3601",2,332,370,3.5f),"northwest coil contact");
        actions.Wait(306);
        Goal("<LOC SCENARIO_0216>","incomplete","(2/4)");
    }

    void EasternCoils() {
        Buy("CLP_TRIARMORHALFSPEED",3);
        Buy("CLA_POWERDETONATE",4);
        // Move the commander behind the airfields as the counterattack
        // arrives. Keep the same aircraft selected for both eastern coils.
        Send(acu,201,833);
        Send(gunship,499,791);
        actions.Wait(331);
        Require(AttackContact("scb3601",2,783,818,3.5f),"southeast coil contact");
        actions.Wait(251);
        Buy("CCB_TRAINING1",3);
        Buy("CCB_TRAINING2",4);
        actions.Wait(103);
        MoveSelected("patrol",679,762,true);
        actions.Wait(158);
        Require(AttackContact("scb3601",2,745,777,3.5f),"northeast coil contact");
        actions.Wait(302);
        Goal("<LOC SCENARIO_0216>","complete","(4/4)");
        Goal("<LOC SCENARIO_0214>","incomplete","(0/1)");
        Script(S,R"lua(
            local i=ScenarioInfo
            for _,c in i.ArtifactPowerCoils do assert(c:IsDead()) end
            assert(not i.GAUGE_CDR:IsDead() and not i.VictoryStarted)
        )lua");
    }

    void Gauge() {
        actions.Wait(325);
        Buy("CLU_CREX",14);
        MoveSelected("patrol",709,317,true);
        actions.Wait(436);
        Require(Attack(acu,1,6)>0,"Gauge contact");

        for (int n=0;n<2400 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0214>","complete","(1/1)");
        Goal("<LOC SCENARIO_0218>","complete","(1/1)");
        Goal("<LOC SCENARIO_0222>","complete");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.VictoryStarted and i.M1_obj10.Complete and i.S1_obj10.Complete)
            assert(i.S2_obj10.Complete and i.H2_obj10.Complete and not i.HiddenObj_PlayerBuiltExp)
        )lua");
        std::puts("final Gauge defeated, Master of Pawns earned");
    }

    void Run() {
        Defend();
        Airfields();
        WesternCoils();
        EasternCoils();
        Gauge();
        Victory(mission.id,nullptr);
    }
};
} // namespace stockcampaign
