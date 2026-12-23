#pragma once
#include "stock_tutorial_build.h"
#include "stock_play_results.h"

namespace stocktutorial {
using Click=std::function<void(ui::Scene&,const char*)>;

// Bind results before combat ends so the stock OnSync script records
// victory on the same private profile as the front end. This test has
// neither a movie decoder nor a rendering device.
struct Completion {
    stockcampaign::LaunchHost& host;
    Orders& actions;
    stockplay::WindowMovie video;
    stockplay::CampaignResults results;
    Completion(stockcampaign::LaunchHost& context,Production& production)
        :host(context),actions(production.actions),results(actions.view,host) {
        actions.view.profile.Initialize(actions.view.L);
        results.Bind(host.feedback,video,production.painter);
        results.host.movie={};
    }
    void DestroyPair(const char* group,const char* kind,int limit) {
        auto& view=actions.view;
        auto& goal=*view.objectives.items.back();
        Require(goal.complete=="incomplete" && goal.progress=="(0/2)","tutorial enemy buildings");
        actions.Wait(20);
        actions.Wheel(-4);
        actions.Select(actions.commander);
        for (int i=1;i<=2;++i) {
            auto target=std::string("ScenarioInfo.")+group+"["+std::to_string(i)+"]";
            auto pos=actions.Position(target+":GetPosition()");
            auto before=goal.progress;
            actions.RightClick(pos,RULEUCC_Attack);
            for (int t=0;t<limit && goal.progress==before;++t) actions.step();
            Require(goal.progress==(i==1?"(1/2)":"(2/2)"),"tutorial target count");
            auto dead="assert("+target+":IsDead())";
            Script(view.sim.mLua,dead.c_str());
            std::printf("tutorial enemy %s %d destroyed tick %d\n",kind,i,view.sim.mTick);
        }
        Require(goal.complete=="complete","tutorial final combat");
    }
    void Check(const Click& click,const char* operation,const char* following) {
        auto& view=actions.view;
        for (int i=0;i<1000 && !host.dialog.IsOpen();++i) actions.step();
        Script(view.sim.mLua,"assert(ScenarioInfo.OpEnded and ScenarioInfo.OpVictorious)");
        Script(view.L,"assert(playerSync.operation and playerSync.operation.success)");
        for (auto& item:view.objectives.items) Require(item && item->complete=="complete","tutorial goals");
        Require(host.dialog.IsOpen() && host.dialog.Current(),"tutorial victory dialog");
        auto* text=host.dialog.Current()->Find("t_dialog");
        Require(text && text->style.text=="Operation completed","tutorial victory message");
        std::printf("tutorial victory %s tick %d %zu objectives\n",operation,view.sim.mTick,
                    view.objectives.items.size());
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=results.summary;
        Require(summary.active && summary.scene && summary.operation==operation,"tutorial result screen");
        for (auto name:{"op_completed","obj_1_check","obj_2_check","obj_3_check","obj_4_check"}) {
            auto* item=summary.scene->Find(name);
            Require(item && item->visible,"tutorial completion indicator");
        }
        std::string next;
        Require(summary.NextOperation(next) && next==following,"tutorial next operation");
        click(*summary.scene,"btn_nextop");
        stockplay::SessionChange change;
        Require(results.Change(change) && change.kind==stockplay::SessionChange::Kind::Campaign &&
                change.file==following && !change.skipNIS && !host.prefs.HasFile(),"tutorial next request");
        std::printf("tutorial summary requested %s\n",change.file.c_str());
        results.Shutdown();
    }
};

inline void Finish(stockcampaign::LaunchHost& host,Production& production,const Click& click) {
    Require(production.view.objectives.items.size()==15,"first tutorial objectives");
    Completion completion(host,production);
    completion.DestroyPair("EndCombatObjectives","factory",2200);
    completion.Check(click,"SC2_CA_TUT_01","SC2_CA_TUT_02");
}
} // namespace stocktutorial
