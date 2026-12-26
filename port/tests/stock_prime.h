#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct PrimeTime : Pilot {
    explicit PrimeTime(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"prime") {}
    static constexpr Mission mission{"SC2_CA_I06","Illuminate","uil0001","<LOC SCENARIO_0292>",6,15,811,1,0,0,0};
    static constexpr auto acu="uil0001",engineer="uil0002",airfield="uib0002",gantry="uib0011";
    static constexpr auto fighter="uia0104",gunship="uia0103",darkenoid="uix0112";

    void Darkenoid() {
        Goal("<LOC SCENARIO_0292>","incomplete","");
        Goal("<LOC SCENARIO_0290>","incomplete","(0/3)");
        Aim(acu);
        Build(acu,0,"uib0102",{384,0,635});
        Build(engineer,0,"uib0701",Deposit("Mass 11"));
        Build(engineer,1,"uib0701",Deposit("Mass 12"));
        Build(engineer,2,"uib0701",Deposit("Mass 02"));
        Build(engineer,3,"uib0701",Deposit("Mass 10"));
        Buy("ICB_INTEL",2);
        Buy("ICB_ENERGYINCOME",3);
        Buy("ICB_MASSINCOME",4);
        Buy("IAB_BUILDCOST",1);
        Buy("IAB_DAMAGE",3);
        Buy("IAU_GUNSHIP",3);
        Await("uib0102",1,580);
        Aim(acu);
        Build(acu,0,airfield,{368,0,661});
        Build(engineer,0,"uib0702",{367,0,649});
        Build(engineer,1,"uib0101",{371,0,624});
        Build(engineer,2,"uib0101",{400,0,670});
        Build(engineer,3,"uib0701",Deposit("Mass 17"));
        actions.Wait(1031);
        Aim(acu);
        Build(acu,0,airfield,{360,0,637});
        Build(engineer,0,"uib0801",{349,0,647});
        Build(engineer,1,"uib0801",{361,0,626});
        actions.Wait(636);
        Await(airfield,1,340);
        Produce(airfield,0,{{fighter,11},{gunship,28}});
        Await(airfield,2,740);
        Produce(airfield,1,{{gunship,9},{fighter,12},{gunship,26}});
        Aim(acu);
        Build(acu,0,"uib0801",{384,0,660});
        Build(engineer,2,"uib0702",{396,0,678});
        Build(engineer,3,"uib0102",{406,0,655});
        actions.Wait(1185);
        Buy("IAU_CZAR",12);
        Goal("<LOC SCENARIO_0294>","incomplete","(1/2)");
        Aim(acu);
        Build(acu,0,gantry,{359,0,677},Page::Experimental);
        Build(engineer,0,"uib0801",{347,0,662});
        Build(engineer,1,"uib0702",{348,0,632});
        Build(engineer,2,"uib0801",{392,0,689});
        Buy("IAB_HEALTH",3);
        Buy("IAP_ANTIMATTERCHROME",6);
        Await(gantry,1,1360);
        Produce(gantry,0,{{darkenoid,4}});
        Buy("IAB_TRAINING1",3);
        Buy("IAB_TRAINING2",4);
        Buy("IAB_TRAINING3",5);
        Buy("IAB_TRAINING4",6);
        Buy("IAB_TRAINING5",7);
        Buy("IAP_AAFLARE",5);
        Await(darkenoid,1,1320);
        Goal("<LOC SCENARIO_0298>","complete","");
        std::printf("prime Darkenoid completed tick %d\n",view.sim.mTick);
        Buy("IBA_PDHUNKER",1);
        Buy("IBU_SHIELDGENERATOR",5);
        Aim(acu);
        Build(acu,0,"uib0202",{364,0,651},Page::Advanced);
        Build(engineer,0,"uib0801",{334,0,648});
        Build(engineer,1,"uib0102",{375,0,691});
        Build(engineer,2,"uib0702",{402,0,681});
        Buy("IBU_TML",5);
        Buy("IBU_TMLICBMCOMBODEFENSE",10);
        Buy("IBU_LOYALTYGUN",11);
        Goal("<LOC SCENARIO_0294>","complete","(2/2)");
    }

    void Cybran() {
        Send(darkenoid,253,436);
        Send(fighter,243,426);
        Send(gunship,258,447);
        Require(AttackContact("ucl0001",4,0,0,3.5f),"contact");
        actions.Wait(819);
        Goal("<LOC SCENARIO_0290>","incomplete","(1/3)");
        Script(S,"assert(ScenarioInfo.CYBRAN_CDR:IsDead())");
        std::printf("prime Cybran commander defeated tick %d\n",view.sim.mTick);
        Send(darkenoid,492,508);
        Produce(airfield,0,{{fighter,27},{gunship,35}});
        Buy("ICP_ANTIMATTERCHROME",7);
        Aim(acu);
        Build(acu,0,"uib0202",{356,0,661},Page::Advanced);
        actions.Wait(618);
        Aim(acu);
        Build(engineer,0,"uib0702",{332,0,655});
        Build(engineer,1,"uib0701",Deposit("Mass 10"));
        Aim(acu);
        Build(acu,0,airfield,{340,0,675});
        Buy("ICB_TRAINING1",3);
        Buy("ICB_TRAINING2",4);
        Produce(gantry,0,{{darkenoid,4}});
        actions.Wait(652);
        Produce(airfield,0,{{gunship,47},{fighter,12}});
        Aim(acu);
        Build(acu,0,"uib0102",{368,0,661});
        Build(engineer,0,"uib0701",Deposit("Mass 02"));
        Buy("ICB_TRAINING3",5);
        Buy("ICB_TRAINING4",6);
        Aim(acu);
        Build(acu,0,airfield,{330,0,687});
        Build(engineer,0,"uib0102",{346,0,664});
        Buy("ICB_TRAINING5",7);
        Produce(airfield,1,{{fighter,22},{gunship,36}});
        actions.Wait(898);
        Buy("ICA_TELEPORT",6);
        Buy("ICB_TELEPORTDISTANCE",3);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 02"));
        actions.Wait(796);
    }

    void UEF() {
        Send(darkenoid,552,750);
        Send(fighter,533,732);
        Command(acu,0,467,718);
        actions.Wait(127);
        Send(gunship,544,744);
        Require(AttackContact("uul0001",2,0,0,3.5f),"contact");
        // Two teleport points coincide with units under the mouse.
        AbilityOrder(acu,0,548,750,Ability::Teleport,darkenoid);
        actions.Wait(78);
        Require(AttackContact("uul0001",2,0,0,3.5f),"contact");
        actions.Wait(294);
        Goal("<LOC SCENARIO_0290>","incomplete","(2/3)");
        Script(S,"assert(ScenarioInfo.UEF_CDR:IsDead())");
        std::printf("prime UEF commander defeated tick %d\n",view.sim.mTick);
    }

    void ProtectMaddox() {
        Command(acu,0,512,634);
        actions.Wait(146);
        AbilityOrder(acu,0,505,514,Ability::Teleport,"uub0701");
        actions.Wait(203);
        Produce(airfield,0,{{fighter,12},{gunship,44}});
        Produce(airfield,1,{{gunship,40}});
        Send(fighter,506,518);
        Send(gunship,517,488);
        Aim(acu);
        Build(acu,0,"uib0102",{502,0,490});
        actions.Wait(1146);
        Aim(acu);
        Build(acu,0,"uib0102",{523,0,512});
        actions.Wait(248);
        Aim(acu);
        Build(acu,0,"uib0101",{519,0,491});
        actions.Wait(299);
        Send(gunship,518,500);
        actions.Wait(345);
        Buy("IBU_POWERDOME",4);
        Buy("IBB_ENERGYINCOME",5);
        Buy("IBB_MASSINCOME",7);
        Buy("IAB_REGENERATION",3);
        Buy("IAP_PERSISTENTSCORCHBOMB",5);
        Aim(acu);
        Build(acu,0,"uib0202",{503,0,508},Page::Advanced);
        Produce(airfield,0,{{fighter,17},{gunship,32}});
        Aim(acu);
        Build(acu,0,"uib0102",{514,0,494});
        actions.Wait(316);
        Aim(acu);
        Build(acu,0,"uib0101",{520,0,500});
        actions.Wait(470);
        Send(gunship,567,478);
        Send(fighter,562,480);
        actions.Wait(528);
        Send(gunship,590,514);
        Require(AttackContact("uix0111",3,0,0,3.5f),"contact");
        actions.Wait(432);
        Script(S,"assert(not ScenarioInfo.ALLY01_CDR:IsDead())");
        std::printf("prime intercepted Colossus tick %d\n",view.sim.mTick);
    }

    void Rebuild() {
        Command(acu,0,453,559);
        actions.Wait(119);
        Command(acu,0,390,636);
        actions.Wait(120);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 12"));
        actions.Wait(232);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 10"));
        actions.Wait(291);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 17"));
        actions.Wait(245);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 02"));
        actions.Wait(303);
        Aim(acu);
        Build(acu,0,"uib0102",{391,0,638});
        actions.Wait(287);
        Aim(acu);
        Build(acu,0,airfield,{376,0,692});
        actions.Wait(479);
        Aim(acu);
        Build(acu,0,"uib0701",Deposit("Mass 12"));
        actions.Wait(454);
        Produce(airfield,2,{{fighter,22},{gunship,45}});
        Aim(acu);
        Build(acu,0,airfield,{369,0,711});
        actions.Wait(537);
        Aim(acu);
        Build(acu,0,"uib0102",{370,0,675});
        actions.Wait(317);
        Produce(airfield,3,{{gunship,68}});
        Aim(acu);
        Build(acu,0,"uib0202",{372,0,682},Page::Advanced);
        Send(fighter,469,525);
        actions.Wait(1887);
        Send(fighter,531,483);
        Send(gunship,525,491);
        actions.Wait(1686);
        Require(Ready(airfield)==4,"prime airfield recovery");
    }

    void Illuminate() {
        Require(Send(fighter,746,215)>=25,"prime fighter cover");
        Require(Send(gunship,756,221)>=80,"prime gunship assault");
        actions.Wait(275);
        Require(AttackContact(acu,3,0,0,3.5f),"contact");
        for (int n=0;n<2000 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0292>","complete","");
        Goal("<LOC SCENARIO_0290>","complete","(3/3)");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.M1_obj10.Complete and i.M2_obj10.Complete and i.H2_obj10.Complete and i.S1_obj10.Complete)
            assert(i.ILLUM_CDR:IsDead() and not i.ALLY01_CDR:IsDead())
        )lua");
        Victory(mission.id,"SC2_CA_C01");
    }
    void Run() {
        Darkenoid();
        Cybran();
        UEF();
        ProtectMaddox();
        Rebuild();
        Illuminate();
    }
};
} // namespace stockcampaign
