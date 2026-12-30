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
        if (AttackContact("ucs0103",1,0,0,3.5f)) {
            actions.Wait(514);
        } else {
            // The patrol can be west of the player's radar when the air wing
            // first reaches the coast. Look for a visible contact on the way back.
            MoveSelected(fighter,402,807,true);
            actions.Wait(140);
            if (!AttackContact("ucs0103",1,0,0,3.5f)) {
                Send(fighter,316,784);
                actions.Wait(374);
                Require(Attack("ucs0103",1,4)>0,"Salem patrol contact");
            } else actions.Wait(374);
        }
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

    void StrikeCarrier(int number,float x,float z) {
        const auto target="("+std::to_string(number)+"/3)";
        auto sunk=[&]() {
            for (const auto& item:view.objectives.items)
                if (item && item->title.find("<LOC SCENARIO_0205>")==0 && item->progress==target) return true;
            return false;
        };
        int attacks=Attack("ucs0901",1,3);
        if (!sunk()) {
            // A detachment can be lost or lose sight of a moving carrier.
            // Send the remaining gunships to the patrol area before retrying.
            Send(gunship,x,z);
            for (int n=0;n<16 && !sunk();++n) attacks+=Attack("ucs0901",1,1);
        }
        Require(attacks>0 && sunk(),"carrier patrol contact or completion");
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
        StrikeCarrier(2,690,719);
        Goal("<LOC SCENARIO_0205>","incomplete","(2/3)");
        if (!view.orders.Selected().empty()) MoveSelected("patrol",524,493,true);
        else Send(gunship,524,493);
        actions.Wait(259);
        StrikeCarrier(3,504,506);
        Goal("<LOC SCENARIO_0205>","complete","(3/3)");
        Goal("<LOC SCENARIO_0203>","incomplete","(0/1)");
    }

    // Which gunships survive the carrier raid can depend on briefing timing.
    // Check the selected wing and every live member's actual command instead
    // of assuming the formation still has a particular number of survivors.
    void CheckWingOrder(bool attack) {
        const auto owned=actions.Own(gunship);
        std::vector<EntId> ids;
        for (auto& pair:view.orders.Selected()) {
            auto* unit=dynamic_cast<UserUnit*>(pair.second.Get());
            Require(unit && !unit->mBeingBuilt && std::find(owned.begin(),owned.end(),unit)!=owned.end(),
                    "surface selection contains a non-gunship");
            ids.push_back(unit->mId);
        }
        Require(!ids.empty(),"surface gunship selection");
        actions.step();
        unsigned live=0,orders=0;
        for (auto id:ids) {
            auto* unit=view.receiver.FindUnit(id);
            if (!unit || unit->mDead) continue;
            ++live;
            auto* order=unit->mQueue?unit->mQueue->First():nullptr;
            if (!order) continue;
            if (!attack) {
                if (order->Type()==UNITCOMMAND_Move || order->Type()==UNITCOMMAND_FormMove) ++orders;
            } else if (order->Type()==UNITCOMMAND_Attack || order->Type()==UNITCOMMAND_FormAttack) {
                auto target=order->Target(view.orders.entities);
                auto* aim=dynamic_cast<UserUnit*>(target.entity.Get());
                if (aim && aim->mBlueprint && aim->mBlueprint->mBlueprintId=="uil0001"
                    && ((aim->mId.value>>20)&255u)==1) ++orders;
            }
        }
        std::printf("surface wing %s selected %zu live %u orders %u\n",attack?"attack":"move",ids.size(),live,orders);
        Require(orders && orders==live,"surface incomplete gunship order");
    }

    void Stockwell() {
        Buy("CAB_TRAINING5",7);
        Send(gunship,651,407);
        CheckWingOrder(false);
        actions.Wait(471);
        int attacks=0;
        for (int n=0;n<5 && !completion.host.dialog.IsOpen();++n) {
            bool issued=!actions.Camera().IsNISMode() && AttackContact("uil0001",1,0,0,3.5f);
            if (issued) {
                CheckWingOrder(true);
                ++attacks;
            }
            actions.Wait(issued?79:80);
        }
        Require(attacks>0,"Stockwell contact");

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
