#include "stock_world_input.h"
#include "stock_objective.h"
#include "../src/moho/ResearchView.h"
#include "../src/moho/HudTooltip.h"
#include "../src/moho/UserResearch.h"

namespace stockobjective {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

void Play(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session s(sim,client);
    s.Prepare("");
    Assets assets;
    ui::ScenePainter painter(assets);
    if (!painter.Initialize(s.L)) throw std::runtime_error(painter.Error());
    ui::ResearchView tree(s.L,s.orders,painter);
    if (!tree.Load(1366,768)) throw std::runtime_error(tree.Error());
    {
        ui::Scene tipScene;
        if (!painter.Load(tipScene,s.L,"hud_tip",1366,768)) throw std::runtime_error(painter.Error());
        ui::HudTooltipHost owner;
        owner.lua=s.L;
        ui::HudTooltip tip(owner);
        tip.Attach(tipScene);
        ui::ObjectiveView view(s.L,s.objectives,painter);
        view.BindTooltip(tip);
        if (!view.Load(1366,768,nullptr,&tree)) throw std::runtime_error(view.Error());
        Require(!tip.requested && !tipScene.visible && tip.active &&
                tip.group==tipScene.Find("ttip_large") && tip.closeGroup && tip.closeGroup->visible,
                "PC objective layout prepared before first tip");
        tip.UseSimple();
        tip.Show(true);
        Require(tipScene.visible && !tip.active && !tip.closeGroup->visible,"Ordinary hover hides Close");
        tip.Show(false);
        auto control=[&](const char* name) {
            auto* e=view.Find(name);
            Require(e!=nullptr,name);
            return e;
        };
        auto* first=control("b_obj_icon_1");
        auto* popup=control("g_objective_popup");
        auto* labels=control("g_labels");
        auto* zoom=control("btn_zoomto");
        auto* close=control("btn_close");
        auto* progress=control("label_objective_status");
        auto* message=control("label_objcomplete");
        auto* row=control("obj_res_01");
        Require(first->kind==ui::Kind::Toggle,"objective radio button");
        for (auto* e:{zoom,close,row}) Require(e->kind==ui::Kind::Button,"objective push button");
        auto hit=[&](const ui::Element* e) {
            auto r=e->rect;
            return view.At((r.x0+r.x1)/2,(r.y0+r.y1)/2);
        };
        view.Tick(nullptr,.1f);
        Require(!hit(first),"empty button");
        Script(s.L,R"lua(
            local saved=Sync
            Sync={UnitData={},ReleaseIds={},ObjectivesTable={task={
                type='Primary',title='Locate',description='Move to the marker',progress='(1/3)',
                targets={{Type='Position',Value={64,0,64}}}
            }}}
            OnSync()
            Sync=saved
        )lua");
        view.Tick(nullptr,.1f);
        Require(first->enabled && hit(first)==first,"mission button");
        view.Tick(first,.1f);
        Require(labels->visible && !popup->visible,"mission hover");
        Require(view.Click(*first,false) && popup->visible && zoom->enabled,"mission click");
        Require(progress->style.text=="(1/3)" && control("label_obj_text")->style.text=="Move to the marker",
                "mission text");
        Require(control("label_objective_name")->style.text=="Primary - Locate" &&
                message->style.text=="Objective Added: Locate","mission captions");
        std::printf("objective %s %s status %s\n",control("label_objective_name")->style.text.c_str(),
                    progress->style.text.c_str(),message->style.text.c_str());
        Script(s.L,R"lua(
            local saved=Sync
            Sync={UnitData={},ReleaseIds={},ObjectivesUpdateTable={
                {tag='task',updateField='progress',updateData='(2/3)'}
            }}
            OnSync()
            Sync=saved
        )lua");
        view.Tick(zoom,.1f);
        Require(progress->style.text=="(2/3)" && hit(zoom)==zoom,"mission progress");
        Require(view.Click(*zoom,false) && s.objectives.items.front()->index==0,"zoom request");
        Require(hit(close)==close && view.Click(*close,false) && !popup->visible,"mission close");
        s.objectives.items.front()->index=-1;
        Require(view.Click(*first,true) && s.objectives.items.front()->index==0 && !popup->visible,
                "mission shortcut");
        Require(view.Click(*first,false) && popup->visible,"reopen mission");
        Script(s.L,R"lua(
            SetObjectivesUpdate({{tag='task',updateField='complete',updateData='complete'}})
            SetObjectives({tech={type='Secondary',title='Unlock',targets={
                {Type='Research',Name='Regeneration',Value='ULB_REGENERATION'}
            }}})
        )lua");
        view.Tick(nullptr,.1f);
        Require(!popup->visible && hit(first)==first,"mission replacement");
        Require(view.Click(*first,false) && popup->visible && row->visible,"research objective");
        Require(!control("obj_res_01_icon")->style.textures[0].empty(),"research layout icon");
        Require(hit(row)==row && view.Click(*row,false),"research row button");
        auto* node=tree.Find("ULB_REGENERATION");
        Require(!popup->visible && tree.Open() && tree.Nodes()==24 && node && node->checked,"research focus");
        auto* single=tree.Find("g_faction");
        auto* multi=tree.Find("g_factionswitch");
        auto* logo=tree.Find("faction");
        Require(single && multi && logo && single->visible && !multi->visible &&
                logo->style.textures[0]=="/textures/ui/common/pc/frontend/skirmish/faction_uef.dds",
                "research army logo");
        auto* icon=tree.Find("icon_ULB_REGENERATION");
        auto* path=tree.Find("prereq_ULB_HEALTH_ULB_REGENERATION");
        Require(icon && !icon->style.textures[0].empty() && path && path->order==500 &&
                !path->style.textures[0].empty(),"research icon and prerequisite path");
        auto* over=tree.Find("over_ULB_REGENERATION");
        Require(over && over->visible,"research overlay");
        tree.Hover(node);
        auto* bg=tree.Find("ttip_bg");
        auto* title=tree.Find("ttip_title");
        auto* cost=tree.Find("ttip_cost");
        auto* text=tree.Find("ttip_descript");
        auto* prereq=tree.Find("g_prereq");
        Require(title && !title->style.text.empty() && text && !text->style.text.empty() &&
                cost && !cost->style.text.empty() && bg && bg->rect.y1==node->rect.y0 &&
                bg->rect.x0==node->rect.x0+(node->rect.x1-node->rect.x0)/2-(bg->rect.x1-bg->rect.x0)/2 &&
                over->visible && prereq && !prereq->visible,"research node tooltip");
        const auto firstTitle=title->style.text;
        tree.Hover(nullptr);
        Require(!over->visible,"research rolloff");
        auto* child=tree.Find("ULB_HEALTH");
        Require(child!=nullptr,"research prerequisite target");
        tree.Hover(child);
        auto* condition=tree.Find("ttip_prerequisite");
        Require(prereq->visible && condition && firstTitle=="Regeneration" &&
                condition->style.text=="Prerequisites: Weapon Range or Regeneration" &&
                title->style.text=="Health" && cost->style.text=="3","research prerequisite tooltip");
        std::printf("tooltip %s cost %s %s\n",title->style.text.c_str(),cost->style.text.c_str(),
                    condition->style.text.c_str());
        tree.Hover(nullptr);
        std::printf("research %s %s nodes %u\n",tree.Group().c_str(),node->name.c_str(),tree.Nodes());
        auto* air=tree.Find("rb_air");
        auto* land=tree.Find("rb_land");
        Require(air && land && tree.Click(*air) && tree.Group()=="AIR" && air->checked &&
                !land->checked && tree.Nodes(),"research air category");
        Require(tree.Click(*land) && tree.Group()=="LAND" && land->checked && !air->checked &&
                tree.Nodes()==24,"research land category");
        auto* army=s.orders.player?s.orders.player->Army(s.orders.view.army):nullptr;
        auto* points=tree.Find("label_research_points");
        node=tree.Find("ULB_REGENERATION");
        Require(army && points && node,"research display binding");
        auto& total=army->mVariable.mEconomy.mValues[0].mResearch;
        const auto saved=total;
        const auto originalLabel=points->style.text;
        total=103.75f;
        UserResearchChange::Updates().Notify({*army,unsigned(node->userData)});
        Require(points->style.text=="99","research label upper bound");
        total=saved;
        UserResearchChange::Updates().Notify({*army,unsigned(node->userData)});
        Require(points->style.text==originalLabel,"research label restored");
        tree.Close();
        view.Tick(nullptr,.1f,true);
        Require(!hit(first),"hidden mission panel");
        view.Tick(nullptr,.1f);
        Require(hit(first)==first,"restored mission panel");
        Require(view.Error().empty(),"mission texture or binding");
    }
    Require(s.objectives.items.empty() && !s.objectives.refresh && !s.objectives.completed,
            "objective panel teardown");
    Require(!lua_gettop(s.L),"mission Lua stack");
    while (sim.mTick<80) client.Advance();
    std::printf("objective scene bindings released, texture requests %u\n",assets.requests);
}
} // namespace stockobjective

int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        return stockskirmish::Run(false,stockobjective::Play,argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock objective check failed at %s\n",e.what());
        return 1;
    }
}
