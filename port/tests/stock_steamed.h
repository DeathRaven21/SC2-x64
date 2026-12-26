#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct Steamed : Pilot {
    explicit Steamed(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"steamed") {}
    static constexpr Mission mission{"SC2_CA_I04","Illuminate","uil0001","<LOC SCENARIO_0268>",4,20,210,1,0,0,0};
    static constexpr auto acu="uil0001",engineer="uil0002",airfield="uib0002",gantry="uib0011";
    static constexpr auto fighter="uia0104",gunship="uia0103",urchinow="uix0101",colossus="uix0111";

    void Prepare() {
        Goal("<LOC SCENARIO_0268>","incomplete","(0/2)");
        Aim(acu);
        Build(acu,0,"uib0102",{517,0,766});
        Build(engineer,0,"uib0701",Deposit("Mass 14"));
        Build(engineer,1,"uib0701",Deposit("Mass 13"));
        Produce("uib0001",0,{{"uil0105",6},{"uil0104",12}});
        Buy("ICB_INTEL",2);
        Buy("ICB_ENERGYINCOME",3);
        Buy("ICB_MASSINCOME",4);
        Await("uib0102",1,525);
        Aim(acu);
        Build(acu,0,"uib0801",{519,0,780});
        Build(engineer,0,"uib0702",{511,0,788});
        Build(engineer,1,"uib0102",{495,0,757});
        actions.Wait(680);
        Aim(acu);
        Build(acu,0,"uib0801",{498,0,774});
        Build(engineer,0,airfield,{522,0,795});
        Build(engineer,1,"uib0101",{492,0,747});
        actions.Wait(2297);
        Goal("<LOC SCENARIO_0270>","incomplete","(0/3)");
    }
    void Experimentals() {
        Buy("ILB_RANGE",2);
        Buy("ILU_ASSAULTBOT",3);
        Buy("ILU_URCHINOW",7);
        Buy("ILB_BUILDCOST",1);
        Buy("ILB_REGENERATION",3);
        Buy("ILU_ANTIMISSILE",4);
        Aim(acu);
        Build(acu,0,gantry,{477,0,779},Page::Experimental);
        Build(engineer,0,"uib0801",{492,0,791});
        Build(engineer,1,"uib0702",{497,0,783});
        Produce(airfield,0,{{fighter,14}});
        actions.Wait(656);
        Produce(gantry,0,{{urchinow,9}});
        Aim(engineer);
        Build(engineer,0,"uib0702",{538,0,787});
        Aim(acu);
        Build(acu,0,"uib0801",{506,0,803});
        actions.Wait(1174);
        Buy("ILB_DAMAGE",4);
        Buy("ILU_WILFINDJA",7);
        Buy("ILB_DAMAGE2",7);
        Buy("ILU_UNIVERSALCOLOSSUS",15);
        actions.Wait(2832);
        Goal("<LOC SCENARIO_0270>","complete","(3/3)");
        Goal("<LOC SCENARIO_0272>","complete");
        std::printf("steamed research and Experimental Fanatic tick %d\n",view.sim.mTick);
    }
    void East() {
        Buy("IAB_BUILDCOST",1);
        Buy("IAB_DAMAGE",3);
        Buy("IAU_GUNSHIP",3);
        Buy("IAB_TRAINING1",3);
        Buy("IAB_TRAINING2",4);
        Buy("IAB_TRAINING3",5);
        Produce(airfield,0,{{gunship,48}});
        Aim(acu);
        Build(acu,0,airfield,{546,0,804});
        Aim(engineer);
        Build(engineer,0,airfield,{497,0,815});
        Produce(gantry,0,{{colossus,3}});
        Await(airfield,2,1680);
        Produce(airfield,1,{{fighter,8},{gunship,26}});
        Buy("IAB_TRAINING4",6);

        Send(urchinow,707,604);
        Send("uil0104",700,605);
        actions.Wait(850);
        Send(urchinow,775,520);
        Send("uil0104",744,560);
        actions.Wait(1128);
        Send(urchinow,766,522);
        Require(AttackContact("uul0001",3,0,0,3.5f),"steamed eastern commander contact");
        actions.Wait(1640);
        Goal("<LOC SCENARIO_0268>","incomplete","(1/2)");
        Script(S,"assert(ScenarioInfo.ENEMLAND_CDR:IsDead() and not ScenarioInfo.ENEMAIR_CDR:IsDead())");
        std::printf("steamed east defeated, north alive tick %d\n",view.sim.mTick);
    }
    void North() {
        Produce(airfield,0,{{fighter,18},{gunship,17}});
        Produce(airfield,1,{{gunship,24}});
        Produce(gantry,0,{{colossus,3}});
        actions.Wait(2820);
        Await(gunship,63,4050);
        Send(colossus,508,352);
        actions.Wait(910);
        Send(fighter,510,358);
        Send(gunship,516,269);
        actions.Wait(590);
        Require(AttackContact("uul0001",2,0,0,3.5f),"steamed northern commander contact");
        for (int n=0;n<1800 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0268>","complete","(2/2)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and i.S1_obj10.Complete and i.H1_obj10.Complete)
        )lua");
        Victory(mission.id,"SC2_CA_I05");
    }
    void Run() {
        Prepare();
        Experimentals();
        East();
        North();
    }
};
} // namespace stockcampaign
