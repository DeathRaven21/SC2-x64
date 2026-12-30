#pragma once
#include "stock_campaign_viewport.h"
#include "stock_campaign_orders.h"
#include <cstdio>
#include <initializer_list>

namespace stockcampaign {

// Actions used by the later campaign missions. Select the actual builder
// and hit its construction controls. Resolve unit IDs again after waiting
// because a selected engineer or target may have died during the battle.
struct Pilot : CampaignOrders {
    static constexpr bool openingProgress=true;
    stocktutorial::Completion completion;
    stocktutorial::Click click;

    Pilot(LaunchHost& host,stocktutorial::Orders& input,const char* name)
        :CampaignOrders{input,name},completion(host,production),
         click{[&host](ui::Scene& scene,const char* button) { ClickButton(host,scene,button); }} {}

    UserUnit& Unit(const char* id,unsigned n=0) {
        auto owned=actions.Own(id);
        if (n>=owned.size() || owned[n]->mBeingBuilt)
            throw std::runtime_error(std::string("campaign unit unavailable: ")+id);
        return *owned[n];
    }
    void Aim(const char* id,unsigned n=0) { Focus(Unit(id,n).mPosition); }

    void Await(const char* id,int count,int budget) {
        for (int i=0;i<budget && Ready(id)<count;i+=5) actions.Wait(5);
        if (Ready(id)<count) throw std::runtime_error(std::string("campaign production timeout: ")+id);
    }
    void AwaitGoals(unsigned count,int budget) {
        for (int i=0;i<budget && view.objectives.items.size()<count;++i) actions.step();
        Require(view.objectives.items.size()==count,"campaign objective count");
    }
    void Goal(const char* loc,const char* state,const char* progress=nullptr) const {
        for (auto& item:view.objectives.items) {
            if (!item || item->title.find(loc)!=0) continue;
            if (item->complete==state && (!progress || item->progress==progress)) return;
            break;
        }
        throw std::runtime_error(std::string("campaign objective mismatch: ")+loc);
    }
    // Use the campaign's keyboard bindings and check the resulting sim order.
    enum class Ability { Capture, Teleport, Jump };
    void Command(const char* id,unsigned n,float x,float z,const char* expectedTarget=nullptr) {
        AbilityOrder(id,n,x,z,expectedTarget?Ability::Capture:Ability::Teleport,expectedTarget);
    }
    void AbilityOrder(const char* id,unsigned n,float x,float z,Ability ability,
                      const char* expectedTarget=nullptr,bool queued=true) {
        const bool capture=ability==Ability::Capture;
        const bool jump=ability==Ability::Jump;
        const auto action=capture?RULEUCC_Capture:(jump?RULEUCC_Jump:RULEUCC_Teleport);
        const auto type=capture?UNITCOMMAND_Capture:(jump?UNITCOMMAND_Jump:UNITCOMMAND_Teleport);
        auto selected=Unit(id,n).mId;
        Aim(id,n);
        auto* source=view.receiver.FindUnit(selected);
        Require(source && !source->mDead,"campaign order source");
        actions.Select(*source);
        actions.Wheel(-2);
        auto pixel=actions.Aim({x,view.sim.mMap->SurfaceHeight(x,z),z});
        auto& viewport=actions.viewport;
        auto& keys=UIKeyMap::Get();
        keys.Clear();
        view.keyboard.Bind(view.L);
        Require(keys.Initialize(view.L),"campaign key map");
        const int raw=capture?'C':(jump?'J':'T');
        MauiKeyEvent key{MET_Char,KeycodeMSWToMaui(raw),raw,false,!capture,false};
        keys.HandleKey(key,0);
        keys.Clear();
        Require(GetUserCommandMode(view.L).name=="order","campaign ability hotkey");
        auto& hit=Hover(pixel);
        auto* target=dynamic_cast<UserUnit*>(hit.target.Get());
        if (expectedTarget)
            Require(target && target->mBlueprint && target->mBlueprint->mBlueprintId==expectedTarget,
                    "campaign ability target");
        else {
            // A moving unit can cover the teleport's landing point.
            // Check nearby ground with the cursor at this same simulation tick.
            if (ability==Ability::Teleport && target) {
                std::printf("%s occupied ability destination by %s at tick %d\n",label,
                            target->mBlueprint?target->mBlueprint->mBlueprintId.c_str():"?",view.sim.mTick);
                for (int i=0;i<32 && target;++i) {
                    const float angle=float(i%8)*.78539816f;
                    const float radius=1.f+float(i/8);
                    auto px=x+radius*std::sin(angle),pz=z+radius*std::cos(angle);
                    auto candidate=actions.Camera().Project({px,view.sim.mMap->SurfaceHeight(px,pz),pz});
                    auto& over=Hover(candidate);
                    if (over.valid && !over.target.Get()) {
                        pixel=candidate;
                        target=nullptr;
                    }
                }
            }
            Require(!capture && hit.valid && !target,"campaign ability destination");
        }
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=1;
        mouse.modifiers=8;
        Require(viewport.HandleEvent(mouse) && viewport.input.primary.event.action==action,"campaign order");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        viewport.HandleEvent(mouse);
        actions.step();
        auto* owner=view.receiver.FindUnit(selected);
        auto* order=owner && !owner->mDead && owner->mQueue?owner->mQueue->First():nullptr;
        Require(owner && !owner->mDead && (queued?(order && order->Type()==type):!order),"campaign queue");
    }
    using Page=ui::ConstructionTab;
    void SelectPage(Page page) {
        production.Update();
        Require(page==Page::Advanced || page==Page::Experimental,"campaign construction page");
        const unsigned index=page==Page::Advanced?2:3;
        if (production.bar.SelectedTab()==index) return;
        auto* tab=production.scene.Find(index==2?"rb_tab_2":"rb_tab_3");
        Require(tab && tab->enabled && tab->visible && tab->userData==int(page),"campaign structures tab");
        auto rect=tab->rect;
        auto hit=production.bar.Hit((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
        Require(hit.control==tab && hit.kind==ui::ConstructionBar::Kind::ConstructionTabSelect &&
                ui::construction::Activate(production.bar,hit,view.orders,{})==ui::construction::Result::Changed,
                "campaign open construction tab");
    }
    void Build(const char* builder,unsigned n,const char* id,gpg::Vector3 position,Page page=Page::None) {
        auto& u=Unit(builder,n);
        actions.Select(u);
        if (page!=Page::None) SelectPage(page);
        production.Place(u,id,position);
        actions.Wait(2);
    }
    void Produce(const char* factory,unsigned n,std::initializer_list<std::pair<const char*,int>> queue) {
        Aim(factory,n);
        auto& u=Unit(factory,n);
        actions.Select(u);
        for (auto [id,count]:queue) for (int i=0;i<count;++i) production.Queue(u,id);
    }
    // Double-click a unit with the whole formation in view. The ordinary
    // selection code still decides which units belong to the group.
    std::size_t Group(const char* id) {
        for (int n=0;n<8 && actions.Camera().Distance()>450;++n) actions.Wheel(1);
        // A replacement still on the production line can be the first
        // owned unit after a strike. It is a valid camera reference.
        // SelectGroup clicks only finished units and verifies selection.
        auto group=actions.Own(id);
        Require(!group.empty(),"campaign group absent");
        Focus(group.front()->mPosition);
        for (int n=0;n<10 && actions.Camera().Distance()<800;++n) actions.Wheel(-1);
        return SelectGroup(id);
    }
    std::size_t Send(const char* id,float x,float z) {
        auto count=Group(id);
        MoveSelected(id,x,z,true);
        return count;
    }
    // Shift-click a detachment in the view, leaving the remaining escort
    // on station. Do not change the camera or run the simulation during selection.
    void Detachment(const char* id,int requested,float nearX,float nearZ,float x,float z) {
        Focus({nearX,view.sim.mMap->SurfaceHeight(nearX,nearZ),nearZ});
        int count=0;
        for (auto* unit:actions.Own(id)) {
            if (unit->mDead || unit->mBeingBuilt) continue;
            auto pixel=actions.Camera().Project(unit->mPosition);
            if (pixel.x<=200 || pixel.x>=1080 || pixel.y<=145 || pixel.y>=575 ||
                Hover(pixel).target.Get()!=unit) continue;
            actions.Select(*unit,false,count>0);
            if (++count==requested) break;
        }
        std::printf("%s detachment %s %d/%d tick %d\n",label,id,count,requested,view.sim.mTick);
        Require(count==requested && view.orders.Selected().size()==std::size_t(requested),
                "campaign detachment selection");
        MoveSelected(id,x,z,true);
    }

    int Attack(const char* id,int army,int attempts) {
        int orders=0;
        for (int i=0;i<attempts && !completion.host.dialog.IsOpen();++i) {
            if (!actions.Camera().IsNISMode() && AttackContact(id,army,0,0,3.5f)) ++orders;
            actions.Wait(80);
        }
        return orders;
    }

    void Victory(const char* id,const char* next,bool allSecondary=true,unsigned unfinished=0) {
        auto& host=completion.host;
        for (int n=0;n<2400 && !host.dialog.IsOpen();++n) actions.step();
        const auto count=view.objectives.items.size();
        unsigned incomplete=0;
        for (auto& item:view.objectives.items) {
            Require(bool(item),"missing campaign objective");
            if (item->complete!="complete") ++incomplete;
        }
        Require(incomplete==unfinished,"campaign unfinished objectives");
        Script(S,R"lua(
            local i=ScenarioInfo
            assert(i.OpEnded and i.OpVictorious and not i.PLAYER_CDR:IsDead())
        )lua");
        const auto report=Read(view.L,R"lua(
            local x=playerSync.operation
            local c=import('/lua/user/prefs.lua').GetFromCurrentProfile('campaign')
            local y=c[x.campaignID][x.opKey]
            assert(x.success and x.difficulty==2 and x.allPrimary)
            assert(y.success and y.allPrimary and y[2].allPrimary and y[2].ScoreSummary)
            assert(x.allSecondary==y.allSecondary and x.allSecondary==y[2].allSecondary)
            assert(table.getsize(x.completedObjectives)==table.getsize(y.completedObjectives))
            for _,title in x.completedObjectives do assert(table.find(y.completedObjectives,title)) end
            return x.opKey..' '..table.getsize(y.completedObjectives)..' '..tostring(x.allSecondary)
        )lua");
        const auto expected=std::string(id)+" "+std::to_string(count-unfinished)+(allSecondary?" true":" false");
        if (report!=expected)
            throw std::runtime_error("campaign saved objectives: expected "+expected+", got "+report);
        Require(host.dialog.IsOpen() && host.dialog.Current(),"missing campaign victory");
        auto* message=host.dialog.Current()->Find("t_dialog");
        Require(message && message->style.text=="Operation completed","campaign victory message");
        click(*host.dialog.Current(),"b_1_1");
        auto& summary=completion.results.summary;
        Require(summary.active && summary.scene && summary.operation==id,"campaign victory summary");
        auto* win=summary.scene->Find("op_completed");
        auto* loss=summary.scene->Find("op_failed");
        Require(win && win->visible && loss && !loss->visible,"campaign victory indicators");
        for (unsigned n=1;n<=6;++n) {
            auto key=std::to_string(n);
            auto* row=summary.scene->Find(("g_obj_"+key).c_str());
            auto* check=summary.scene->Find(("obj_"+key+"_check").c_str());
            Require(row && row->visible==(n<=count),"campaign summary rows");
            if (n<=count) {
                const bool done=view.objectives.items[n-1]->complete=="complete";
                Require(check && check->visible==done,"campaign summary check mark");
            }
        }
        std::string following;
        if (!next) {
            Require(std::string(id)=="SC2_CA_C06","unexpected campaign finale");
            auto* advance=summary.scene->Find("btn_nextop");
            Require(advance && !advance->visible && !summary.NextOperation(following),
                    "unexpected next operation after the finale");
            host.Click(*summary.scene,"QuitToMainMenu");
            stockplay::SessionChange change;
            Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Lobby &&
                    change.file.empty() && !host.prefs.HasFile(),"campaign finale exit");
            completion.results.Shutdown();
            std::printf("%s victory %s tick %d goals %zu campaign complete\n",label,id,view.sim.mTick,count);
            return;
        }
        Require(summary.NextOperation(following) && following==next,"campaign next operation");
        click(*summary.scene,"btn_nextop");
        stockplay::SessionChange change;
        Require(completion.results.Change(change) && change.kind==stockplay::SessionChange::Kind::Campaign &&
                change.file==next && !change.skipNIS && !host.prefs.HasFile(),"campaign next request");
        completion.results.Shutdown();
        host.catalog.Activate(true);
        Require(host.catalog.menu && host.catalog.menu->visible,"campaign catalog");
        if (std::string(next)=="SC2_CA_C01") {
            auto* faction=host.catalog.menu->Find("campaign_cybran");
            Require(faction && faction->enabled,"Cybran faction unlock");
            host.Click(*host.catalog.menu,"SelectFaction","Cybran");
            auto* first=host.catalog.menu->Find("progress_sc2_ca_c01");
            Require(first && first->enabled && host.catalog.operation==next,"first Cybran operation");
        }
        Require(host.catalog.completed.count(next),"campaign operation unlock");
        std::printf("%s victory %s tick %d goals %zu next %s\n",label,id,view.sim.mTick,count,next);
    }
};

template<class Route>
void PlayRoute(CampaignViewport& play) {
    while (play.frames<3400 && (!play.firstObjective || !play.active)) play.Step();
    const auto& list=play.view.objectives.items;
    Require(play.ready==play.mission.ready && play.firstDialogue && play.firstObjective &&
            play.active && (!Route::openingProgress || play.updates) && !list.empty() &&
            list.front()->title.find(play.mission.objective)==0,"campaign route opening");
    std::printf("starting %s ready %d dialogue %d objective %d control %d\n",
                play.mission.id,play.ready,play.firstDialogue,play.firstObjective,play.active);
    stocktutorial::Orders input{play.view,play.viewport,*play.Commander(),
        [&] { play.Step(); },[&](int x,int y) { Drag(play.viewport,play.session,play.pointer,x,y); },{},{}};
    MauiEvent enter;
    enter.type=MET_MouseEnter;
    enter.x=640;
    enter.y=360;
    input.viewport.HandleEvent(enter);
    input.Wait(12);
    Route route{play.host,input};
    route.Run();
    Require(!play.host.prefs.HasFile(),"campaign private profile");
}
} // namespace stockcampaign
