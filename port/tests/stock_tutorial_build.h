#pragma once
#include "stock_tutorial_orders.h"
#include "stock_objective.h"
#include "../src/moho/ConstructionOrders.h"
#include "../src/moho/UISceneDraw.h"

namespace stocktutorial {
struct Production {
    using Result=ui::construction::Result;
    Orders& actions;
    stockworld::Session& view=actions.view;
    CUIWorldView& viewport=actions.viewport;
    stockobjective::Assets resources;
    ui::ScenePainter painter{resources};
    ui::Scene scene;
    ui::ConstructionBar bar;

    explicit Production(Orders& controller):actions(controller) {
        if (!painter.Initialize(view.L) || !painter.Load(scene,view.L,"construction",1280,720))
            throw std::runtime_error(painter.Error());
    }
    void Update() {
        if (!bar.Update(scene,painter,view.orders,&view.receiver,&view.services))
            throw std::runtime_error(painter.Error());
    }
    void Pick(UserUnit& builder,const char* blueprint,Result expected) {
        Update();
        Require(scene.visible && bar.BuilderId()==builder.mId.value,"tutorial production owner");
        for (auto& slot:bar.Slots()) {
            if (!slot.blueprint || slot.blueprint->mBlueprintId!=blueprint) continue;
            Require(slot.control && slot.control->visible && slot.control->enabled,"tutorial blueprint button");
            auto rect=slot.control->rect;
            auto hit=bar.Hit((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
            Require(hit.blueprint==slot.blueprint && hit.control==slot.control,"tutorial production slot hit");
            Require(ui::construction::Activate(bar,hit,view.orders,{})==expected,"tutorial production action");
            return;
        }
        throw std::runtime_error(std::string("missing tutorial blueprint ")+blueprint);
    }
    void Place(UserUnit& builder,const char* id,gpg::Vector3 target) {
        auto& sim=view.sim;
        auto* bp=sim.mRules->FindUnit(RResId(id));
        Require(bp && sim.mOccupancy && sim.mResources,"tutorial build blueprint");
        auto& actor=stockskirmish::Actor(sim,builder.mId.value);
        Require(actor.CanBuild(*bp),"tutorial builder eligibility");
        // Search outward from the requested point. Both the player's
        // build preview and the simulation have to accept the site.
        auto find=[&] {
            for (int radius=0;radius<=36;++radius) {
                for (int dz=-radius;dz<=radius;++dz) for (int dx=-radius;dx<=radius;++dx) {
                    if (std::max(std::abs(dx),std::abs(dz))!=radius) continue;
                    BuildSite site{};
                    SCoordsVec2 probe{target.x+dx,target.z+dz};
                    if (!viewport.world.CanBuild(view.services,*bp,probe,site)) continue;
                    if (!sim.mOccupancy->CanBuild(*bp,bp->mFootprint,probe,*sim.mResources,site,false)) continue;
                    target=site.position;
                    target.y=sim.mMap->TerrainSample(target.x,target.z);
                    return true;
                }
            }
            return false;
        };
        Require(find(),"tutorial build site");
        std::printf("build %s at %.1f %.1f\n",id,target.x,target.z);
        auto pixel=actions.Aim(target);
        Pick(builder,id,Result::Placement);
        Require(GetUserCommandMode(view.L).name=="build","tutorial build mode");
        viewport.cursor.viewDistance=actions.Camera().Distance();
        MauiEvent mouse;
        mouse.x=std::lround(pixel.x);
        mouse.y=std::lround(pixel.y);
        mouse.type=MET_MouseMotion;
        viewport.HandleEvent(mouse);
        mouse.type=MET_ButtonPress;
        mouse.keyCode=1;
        mouse.modifiers=8;
        Require(viewport.cursor.current.valid,"tutorial build location");
        Require(viewport.HandleEvent(mouse) && viewport.input.BuildDrag() &&
                viewport.input.primary.event.blueprint==bp,"tutorial placement press");
        mouse.type=MET_ButtonRelease;
        mouse.modifiers=0;
        Require(viewport.HandleEvent(mouse) && !viewport.input.BuildDrag(),"tutorial placement release");
        auto* command=builder.mQueue->Last();
        Require(command && command->Type()==UNITCOMMAND_BuildMobile && command->mConstant.mBlueprint==bp && command->mPending,
                "tutorial build queue");
    }
    void Building(unsigned count,const char* id,const char* next) {
        auto& list=view.objectives.items;
        auto& current=*list.at(count-1);
        for (int i=0;i<1300 && (current.complete=="incomplete" || list.size()<=count);++i) actions.step();
        const auto built=actions.Own(id);
        Require(current.complete=="complete" && current.progress=="(1/1)" && built.size()==1 &&
                !built[0]->mBeingBuilt,"tutorial completed structure");
        Require(list.size()==count+1 && list.back()->title.find(next)==0 &&
                list.back()->complete=="incomplete","tutorial next construction objective");
        std::printf("tutorial building %s finished by tick %d next %s\n",id,view.sim.mTick,
                    list.back()->title.c_str());
    }
    void Factory() {
        actions.Select(actions.commander);
        Place(actions.commander,"uub0001",{160,0,535});
        Building(10,"uub0001","<LOC SCENARIO_0537>");
        Script(view.sim.mLua,"assert(not ScenarioInfo.Obj_Build_Factory.Active and ScenarioInfo.Obj_Build_Mass.Active)");
    }
    void Economy() {
        auto engineers=actions.Own("uul0002");
        Require(engineers.size()==2,"tutorial engineer reinforcement");
        const auto mass=actions.Marker("Mass_03");
        actions.Select(*engineers[0]);
        Place(*engineers[0],"uub0701",mass);
        Building(11,"uub0701","<LOC SCENARIO_0539>");
        auto p=actions.Own("uub0701").front()->mPosition;
        Require(std::abs(p.x-mass.x)<.1f && std::abs(p.z-mass.z)<.1f,"tutorial mass deposit");
        Script(view.sim.mLua,"assert(not ScenarioInfo.Obj_Build_Mass.Active and ScenarioInfo.Obj_Build_Energy.Active)");
        actions.Select(*engineers[1]);
        Place(*engineers[1],"uub0702",{184,0,530});
        Building(12,"uub0702","<LOC SCENARIO_0541>");
        Script(view.sim.mLua,"assert(not ScenarioInfo.Obj_Build_Energy.Active and ScenarioInfo.Obj_MobileBuild.Active)");
    }
    void Queue(UserUnit& factory,const char* id) {
        Pick(factory,id,Result::Changed);
        auto* order=factory.mQueue->Last();
        Require(order && order->Type()==UNITCOMMAND_BuildFactory && order->mConstant.mBlueprint &&
                order->mConstant.mBlueprint->mBlueprintId==id && order->mPending,"tutorial factory queue");
    }
    void Tanks() {
        auto& list=view.objectives.items;
        auto& mobile=*list.at(12);
        // The mission counts survivors from Tank Attack and asks for two
        // additional units. Do not assume a fixed number of survivors.
        const auto before=actions.Own("uul0101").size();
        const auto expected="("+std::to_string(before)+"/"+std::to_string(before+2)+")";
        actions.lesson(13,"<LOC SCENARIO_0541>",expected.c_str(),"TUT02_Obj_MobileBuild_UI");
        auto factories=actions.Own("uub0001");
        Require(factories.size()==1,"tutorial land factory");
        auto& owner=*factories.front();
        actions.Select(owner);
        Queue(owner,"uul0101");
        Queue(owner,"uul0101");
        bool rally=false;
        for (int i=0;i<1400 && mobile.complete=="incomplete";++i) {
            actions.step();
            if (actions.tip("TUT01_Rally_UI")) {
                Require(!rally,"repeated tutorial rally instruction");
                rally=true;
            }
        }
        Require(mobile.complete=="complete" && rally && actions.Own("uul0101").size()==before+2,
                "tutorial tank production");
        std::printf("tutorial tanks %s tick %d\n",mobile.progress.c_str(),view.sim.mTick);
        actions.lesson(14,"<LOC SCENARIO_0545>","","TUT02_Obj_BuildAddon_UI");
        Update();
        auto* tab=scene.Find("rb_tab_2");
        Require(tab && tab->visible && tab->enabled,"tutorial modules tab");
        auto rect=tab->rect;
        auto hit=bar.Hit((rect.x0+rect.x1)/2,(rect.y0+rect.y1)/2);
        Require(hit.kind==ui::ConstructionBar::Kind::ConstructionTabSelect && hit.index==2,
                "tutorial modules tab hit");
        Require(ui::construction::Activate(bar,hit,view.orders,{})==Result::Changed,"tutorial modules tab action");
        Modules(owner);
    }
    void Modules(UserUnit& owner) {
        auto& list=view.objectives.items;
        auto& addon=*list.at(13);
        Queue(owner,"uum0111");
        Queue(owner,"uum0211");
        for (int i=0;i<1500 && (addon.complete=="incomplete" || list.size()<15);++i) actions.step();
        for (auto id:{"uum0111","uum0211"}) {
            auto units=actions.Own(id);
            Require(units.size()==1 && !units.front()->mBeingBuilt,"tutorial completed factory module");
        }
        Require(addon.complete=="complete" && list.size()==15,"tutorial factory modules");
        auto& goal=*list.at(14);
        Require(goal.title.find("<LOC SCENARIO_0549>")==0 && goal.complete=="incomplete" &&
                goal.progress=="(0/2)","tutorial final attack assignment");
        Script(view.sim.mLua,R"lua(
            assert(not ScenarioInfo.Obj_MobileBuild.Active and not ScenarioInfo.Obj_Build_Addon.Active)
            assert(ScenarioInfo.Obj_Combat1.Active and table.getsize(ScenarioInfo.EndCombatObjectives)==2)
        )lua");
        std::printf("tutorial modules complete, final objective %s tick %d\n",goal.title.c_str(),view.sim.mTick);
    }
};
} // namespace stocktutorial
