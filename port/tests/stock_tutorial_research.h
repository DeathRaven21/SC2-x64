#pragma once
#include "stock_tutorial_end.h"
#include "stock_tutorial_tech.h"
#include "../src/moho/ResearchView.h"

namespace stocktutorial {
inline constexpr stockcampaign::Mission researchMission{
    "SC2_CA_TUT_02","Tutorial","uul0001","<LOC SCENARIO_0571>",3,6,194,1,0,0,0
};

// Exercise the same LaunchNext path as the player. In a fresh isolated
// process only the first tutorial has been completed.
inline void StartResearch(stockcampaign::LaunchHost& host) {
    host.catalog.Initialize();
    host.Script(R"lua(
        import('/lua/user/prefs.lua').SetToCurrentProfile('campaign',{
            Tutorial={SC2_CA_TUT_01={allPrimary=true}}
        })
    )lua");
    CampaignSummaryHost actions;
    actions.mission=&host.campaign;
    CampaignSummary summary(actions);
    summary.difficulty=2;
    summary.noNis=false;
    Require(summary.LaunchNext(researchMission.id) && host.launches.Pending(),"tutorial next operation");
}

inline void Research(stockcampaign::LaunchHost& host,Orders& actions,UIWorldMeshBindings& meshes,const Click& click) {
    auto& view=actions.view;
    auto& list=view.objectives.items;
    auto& goal=*list.at(0);
    std::printf("tutorial research %s %s %s\n",goal.title.c_str(),goal.progress.c_str(),goal.complete.c_str());
    Require(goal.title.find(researchMission.objective)==0 && goal.progress=="(0/2)" &&
            goal.complete=="incomplete","research assignment");
    Require(actions.tip("TUT02_Obj_Research_UI"),"tutorial research guidance");
    actions.Wait(12);
    MauiEvent mouse;
    mouse.type=MET_MouseEnter;
    mouse.x=640;
    mouse.y=360;
    actions.viewport.HandleEvent(mouse);
    Production production(actions);
    ui::ResearchView tech(view.L,view.orders,production.painter);
    if (!tech.Load(1280,720)) throw std::runtime_error(tech.Error());
    // The prerequisite spends points. Only the two unlocked technologies
    // count toward the objective.
    for (const auto& purchase:researchLesson) {
        auto id=purchase.id;
        if (!tech.Toggle(true)) throw std::runtime_error(tech.Error());
        Require(tech.Open() && tech.Group()=="LAND","tutorial land research");
        auto* node=tech.Find(id);
        Require(tech.Available()==purchase.before && tech.Nodes()==24,"tutorial research state");
        Require(node && node->enabled,"research node missing");
        auto rect=node->rect;
        auto* hit=tech.At((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
        Require(hit==node,"research node hit");
        if (!tech.Click(*hit)) throw std::runtime_error(tech.Error());
        Require(tech.LastPurchase() && tech.Available()==purchase.after,"research purchase and cost");
        std::printf("tutorial budget %s %d to %d\n",id,purchase.before,tech.Available());
        tech.Close();
        actions.Wait(15);
        auto checked=std::string("assert(ArmyBrains[1]:HasResearched('")+id+"'))";
        Script(view.sim.mLua,checked.c_str());
        Require(goal.progress==purchase.progress,"tutorial research count");
        std::printf("research ordered %s progress %s %s tick %d\n",id,goal.progress.c_str(),
                    goal.complete.c_str(),view.sim.mTick);
    }
    for (int i=0;i<1500 && list.size()<2;++i) actions.step();
    Require(goal.complete=="complete" && list.size()==2,"research lesson complete");
    auto& battle=*list.back();
    Require(battle.title.find("<LOC SCENARIO_0575>")==0 && battle.progress=="(0/5)" &&
            battle.complete=="incomplete","Face Off");
    // NIS_RESEARCH already ordered both groups to Attack_Tank_Dest.
    Require(actions.Own("uul0101").size()==5,"tutorial tank group");
    Script(view.sim.mLua,"assert(ScenarioInfo.Obj_Faceoff.Active and not ScenarioInfo.Obj_Research.Active)");
    for (int i=0;i<900 && list.size()<3;++i) actions.step();
    Require(list.size()==3 && battle.complete=="complete" && battle.progress=="(5/5)","Face Off result");
    std::printf("tutorial face off %s tick %d\n",battle.progress.c_str(),view.sim.mTick);
    Require(list.back()->title.find("<LOC SCENARIO_0577>")==0 && list.back()->progress=="(0/1)" &&
            list.back()->complete=="incomplete","Station to Station");
    auto& unit=actions.commander;
    actions.Wait(15);
    actions.Select(unit);
    production.Place(unit,"uub0801",{720,0,519});
    production.Building(3,"uub0801","<LOC SCENARIO_0579>");
    auto& strategic=*list.at(3);
    actions.Wait(14);
    auto& camera=actions.Camera();
    const auto marker=actions.Marker("ZOOM_OBJ");
    const auto distance=camera.Distance();
    Require(strategic.progress=="(0/1)" && strategic.complete=="incomplete" &&
            meshes.Size()==1 && !camera.IsNISMode(),"tutorial zoom marker");
    for (int i=0;i<16 && strategic.complete=="incomplete";++i) actions.Wheel(-2);
    auto point=camera.Project(marker);
    Require(strategic.complete=="complete" && strategic.progress=="(1/1)" && !meshes.Size() &&
            camera.Distance()>distance && point.x>=320 && point.x<=960 && point.y>=180 && point.y<=540,
            "tutorial strategic zoom");
    Script(view.sim.mLua,"assert(not ScenarioInfo.Obj_Strategic.Active)");
    std::printf("tutorial strategic zoom %.1f to %.1f tick %d\n",distance,camera.Distance(),view.sim.mTick);
    for (int i=0;i<1200 && list.size()<5;++i) actions.step();
    Require(list.size()==5 && list.back()->title.find("<LOC SCENARIO_0583>")==0,
            "The War on Science");
    Completion completion(host,production);
    completion.DestroyPair("ENEM_OBJ","station",3000);
    completion.Check(click,"SC2_CA_TUT_02","SC2_CA_U01");
}
} // namespace stocktutorial
