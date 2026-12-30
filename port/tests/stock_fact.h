#pragma once
#include "stock_campaign_pilot.h"

namespace stockcampaign {
struct FactFinder : Pilot {
    explicit FactFinder(LaunchHost& host,stocktutorial::Orders& controls):Pilot(host,controls,"fact") {}
    static constexpr Mission mission=missions[1]; // SC2_CA_C01
    // Protecting the Brain starts without a numeric progress update.
    static constexpr bool openingProgress=false;
    static constexpr auto acu="ucl0001",engineer="ucl0002",airfield="ucb0002",fighter="uca0104";

    void Shields() {
        Goal("<LOC SCENARIO_0155>","incomplete","");
        Produce(airfield,0,{{fighter,12}});
        Aim(acu);
        Build(acu,0,"ucb0101",{495,0,512});
        Build(engineer,0,"ucb0101",{474,0,526});
        Build(engineer,1,"ucb0101",{528,0,549});
        AwaitGoals(3,905);
        Buy("CBB_BUILDTIME",2);
        Buy("CBB_HEALTH",4);
        Aim(acu);
        Build(acu,0,"ucb0102",{509,0,513});
        Build(engineer,0,"ucb0102",{470,0,542});
        Build(engineer,1,"ucb0102",{523,0,561});
        Buy("CBU_SHIELDGENERATOR",5);
        Aim(acu);
        Build(acu,0,"ucb0202",{492,0,530},Page::Advanced);
        Build(engineer,0,"ucb0202",{478,0,556},Page::Advanced);
        Build(engineer,1,"ucb0202",{513,0,554},Page::Advanced);
        Buy("CBB_BUILDCOST",2);
        Buy("CBB_TRAINING1",3);
        Buy("CBA_POWERDETONATE",3);
        Buy("CBB_RATEOFFIRE",5);
        Goal("<LOC SCENARIO_0161>","complete","(1/1)");
        Require(Ready("ucb0202")>0,"fact shield completion");
        std::printf("fact shield active tick %d\n",view.sim.mTick);
    }
    void Research() {
        Aim(acu);
        Build(acu,0,"ucb0702",{492,0,542});
        Build(engineer,0,"ucb0702",{483,0,560});
        Build(engineer,1,"ucb0702",{512,0,548});
        Buy("CLB_REGENERATION",2);
        Buy("CLB_HYPERALLOYS",3);
        Buy("CLU_MEGALITHII",7);
        Goal("<LOC SCENARIO_0159>","complete","(1/1)");
        std::printf("fact Megalith II researched tick %d\n",view.sim.mTick);
    }
    void Defend() {
        Aim(acu);
        Build(acu,0,"ucb0101",{488,0,537});
        Build(engineer,0,"ucb0102",{458,0,553});
        Build(engineer,1,"ucb0102",{506,0,572});
        Buy("CCB_TRAINING1",3);
#ifdef SC2_RECORD_CAMPAIGN
        // The controlled chapter clock shifts the attacking wave. Move
        // the commander back under cover while the download runs.
        Deploy(acu,494,553,true);
#endif
        Buy("CAB_TRAINING1",3);
        Produce(airfield,0,{{fighter,18}});
        Aim(acu);
        Build(acu,0,"ucb0202",{496,0,554},Page::Advanced);
        Build(engineer,0,"ucb0101",{463,0,534});
        Build(engineer,1,"ucb0101",{508,0,534});
        Buy("CAB_REGENERATION",2);
        Buy("CAB_HEALTH",4);
        Buy("CAP_SHIELDS",7);
        Produce(airfield,0,{{fighter,17}});
        Aim(acu);
        Build(acu,0,"ucb0102",{471,0,573});
        Build(engineer,0,"ucb0101",{448,0,558});
        Build(engineer,1,"ucb0102",{498,0,551});
        actions.Wait(1640);
        // The download can finish before the dialogue assigns the gate.
        // Allow the handoff to complete, but still require the fourth goal.
        AwaitGoals(4,180);
        Goal("<LOC SCENARIO_0155>","complete");
        Goal("<LOC SCENARIO_0157>","incomplete","(0/1)");
        Script(S,"assert(ScenarioInfo.M1_obj10.Complete and not ScenarioInfo.P1_PLAYER_Brain:IsDead())");
        std::printf("fact download complete, gate assigned tick %d\n",view.sim.mTick);
    }
    void Run() {
        Shields();
        Research();
        Defend();
        Deploy(acu,405,575,true);
        for (int n=0;n<1400 && !completion.host.dialog.IsOpen();++n) actions.step();
        Goal("<LOC SCENARIO_0157>","complete","(1/1)");
        Script(S,"assert(ScenarioInfo.M2_obj10.Complete)");
        Victory(mission.id,"SC2_CA_C02");
    }
};
} // namespace stockcampaign
