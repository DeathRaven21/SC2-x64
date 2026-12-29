#include "ResearchView.h"
#include "ResearchTabs.h"
#include "ResearchFactions.h"
#include "ResearchRefresh.h"
#include "ResearchNavigation.h"
#include "UserResearch.h"
#include <cstring>
#include "ObjectivePanel.h"
#include "ArmyVariableData.h"
#include "ResearchRollover.h"
#include "Localization.h"
#include "ResearchControls.h"
#include "LanguageSettings.h"
#include "UserOrder.h"
#include <algorithm>

namespace Moho::ui {
namespace {
constexpr const char* factions[]={"UEF","CYBRAN","ILLUMINATE"};
constexpr const char* tabs[]={"LAND","AIR","NAVAL","STRUCTURES","COMMANDER"};
constexpr unsigned stride=ResearchControls::stride;
using Node=ResearchPanel::Node;
std::string Lower(std::string s) {
    for (auto& c:s) if (c>='A' && c<='Z') c=char(c-'A'+'a');
    return s;
}
} // namespace

ResearchView::ResearchView(lua_State* state,UserOrderContext& client,ScenePainter& scenePainter)
    : L(state),orders(client),painter(scenePainter),panel(L,orders),actions(L,panel),tips(L) {}

void ResearchView::Resize(int w,int h) {
    width=w;
    height=h;
    tree.Arrange(w,h);
    tip.Arrange(w,h);
}

bool ResearchView::Load(int w,int h) {
    width=w;
    height=h;
    ResearchControls(tree,cells,links,highlight.controls).Clear();
    SceneScriptHost config;
    config.state=L;
    config.loadFonts=[] {}; // the shared painter owns the fonts
    captions.Initialize(config);
    definitions=ResearchPanel::ReadScript(L,"/lua/sim/Research.lua","ResearchDefinitions");
    auto layout=ResearchPanel::ReadScript(L,"/lua/ui/game/research/research_layout.lua","research_layout");
    auto grid=ResearchPanel::ReadScript(L,"/lua/ui/game/research/research_grid.lua","research_grid");
    panel.LoadLayout(definitions,layout,ResearchPanel::ReadGrid(grid,false),
                     "icon_"+LanguageSettings::Get().GetLanguageId());
    tips.Load();
    if (!painter.Load(tree,L,"research_tree",w,h) || !painter.Load(tip,L,"research_tip",w,h))
        return false;
    for (auto* name:{"g_main","grid_frame","label_research_points","bg","faction","button_close",
                    "rb_land","rb_air","rb_naval","rb_structures","rb_commander"})
        if (!tree.Find(name)) return Fail(std::string("Missing research control ")+name);
    for (auto* name:{"ttip_bg","ttip_cost","ttip_title","ttip_type","ttip_descript","ttip_affects",
                    "g_prereq","ttip_prerequisite","g_usage_cost","ttip_usage_val","g_unit_cost"})
        if (!tip.Find(name)) return Fail(std::string("Missing research tooltip control ")+name);
    tip.visible=false;
    highlight.tree=&tree;
    highlight.tip=&tip;
    highlight.current=nullptr;
    highlight.controls.clear();
    display.tree=&tree;
    display.controls=&highlight.controls;
    display.focus=[this] {return orders.player?orders.player->Army(orders.view.army):nullptr;};
    display.refresh=[this](Element* e){RefreshCell(e);};
    display.Attach();
    tip.Find("g_usage_cost")->SetVisible(false);
    tip.Find("g_unit_cost")->SetVisible(false);
    shield.name="research_background";
    // The stock window floats above the map. Its border consumes input
    // but the HUD and world remain usable outside it.
    shield.rect=tree.Find("g_main")->rect;
    return true;
}

bool ResearchView::Choose(const std::string& tab) {
    if (faction<0 || faction>=3) return true;
    for (auto* category:tabs) {
        auto* e=tree.Find(("rb_"+Lower(category)).c_str());
        e->checked=tab==category;
        // The PC still opens the Naval tab for Illuminate. Its grid is empty.
        e->enabled=true;
    }
    ResearchTabs selector;
    selector.tree=&tree;
    selector.category=group;
    selector.background=tree.Find("bg");
    bool ok=true;
    selector.rebuild=[&] {
        group=selector.category;
        if (ok) ok=Rebuild();
    };
    selector.refreshImage=[&](Element& e){if (ok) ok=painter.Prepare(e);};
    selector.SetResearchUnitType(tab);
    return ok;
}

bool ResearchView::Faction(int direction) {
    ResearchFactions state;
    state.current=faction;
    state.Collect(orders);
    state.Groups(tree);
    if (direction) {
        state.Cycle(direction>0);
        faction=state.current;
        display.pending=state.dirty;
    }
    if (auto* logo=state.Logo(tree)) if (!painter.Prepare(*logo)) return false;
    return Choose(group);
}

bool ResearchView::Toggle(bool fromHud) {
    return OpenForArmy(fromHud?Request::Hud:Request::Command);
}

bool ResearchView::OpenForArmy(Request request) {
    tipX=tipY=-1;
    auto index=orders.view.army;
    auto* army=index<orders.armies.size()?orders.armies[index]:nullptr;
    if (!army) return true;
    if (request==Request::Objective) actions.Show();
    else if (request==Request::Hud) actions.HudOpenResearch(1);
    else actions.Toggle();
    if (!Open()) return true;
    auto current=army->mFaction;
    if (current<0 || current>=3) {
        Close();
        return true;
    }
    if (current!=faction) group="LAND";
    faction=current;
    return Faction(0);
}

void ResearchView::BindObjectives(ObjectiveResearch& jump) {
    jump.hasArmy=[this] {
        auto index=orders.view.army;
        return Open() && index<orders.armies.size() && orders.armies[index];
    };
    jump.selectCategory=[this](const char* tab) {
        ResearchTabs selector;
        selector.tree=&tree;
        selector.background=tree.Find("bg");
        selector.refreshImage=[this](Element& e){painter.Prepare(e);};
        selector.radio.actions=[this](Element&,const MauiEvent&,const char* name,const char* arg) {
            if (std::strcmp(name,"PlaySound")==0) {
                if (actions.sound) actions.sound(arg);
                return true;
            }
            return std::strcmp(name,"SetResearchUnitType")==0 && Choose(arg);
        };
        selector.Select(tab);
    };
    jump.rebuild=[this,&jump](bool forced) {
        jump.controls.clear();
        if (!Open() || !Rebuild(forced?&jump.group:nullptr)) return;
        for (std::size_t i=0;i<cells.size();i+=stride) jump.controls.push_back(&cells[i]);
    };
    jump.id=[this](const std::string& tech) { return panel.Id(tech); };
    jump.focus=[this](Element& e) {
        highlight.Select(e);
        e.checked=highlight.current==&e;
    };
}

void ResearchView::RefreshCell(Element* button) {
    if (!button || !Open() || faction<0 || faction>=3) return;
    panel.Refresh();
    auto updated=panel.Nodes(std::string(factions[faction])+"_"+group);
    for (auto& node:updated) {
        if (node.tech!=button->name) continue;
        auto offset=std::size_t(button-cells.data());
        ResearchControls::Style(cells,offset/stride,node,panel.Grid());
        nodes[offset/stride]=std::move(node);
        break;
    }
}

bool ResearchView::Rebuild(const std::string* forced) {
    panel.Refresh();
    display.Points();
    ResearchTabs selector;
    selector.faction=factions[faction];
    selector.category=group;
    nodes=panel.Nodes(selector.Layout(forced));
    if (tip.visible) highlight.Hide();
    highlight.current=nullptr;
    bool dirty=true;
    ResearchControls grid(tree,cells,links,highlight.controls);
    grid.Build(panel,nodes,Open(),dirty);
    for (auto* control:highlight.controls)
        if (!painter.Prepare(*control)) return false;
    lastBeat=orders.driver.mBeat;
    if (!RefreshGrid(true)) return false;
    // A forced objective grid also consumes earlier research changes.
    // Rebuilding on the first draw would discard the just-selected tile.
    display.pending=false;
    return true;
}

bool ResearchView::RefreshGrid(bool paths) {
    bool ok=true;
    ResearchRefresh update{nodes,panel.Grid()};
    update.lookup=[this](const std::string& name) -> Element* {
        for (auto& cell:cells) if (cell.name==name) return &cell;
        for (auto& line:links) if (line.name==name) return &line;
        return nullptr;
    };
    update.button=update.image=[&](Element& e){if (ok) ok=painter.Prepare(e);};
    if (paths) update.Lines();
    else update.Prices(Open());
    return ok;
}

const Element* ResearchView::Find(const char* name) const {
    if (auto* e=tree.Find(name)) return e;
    for (auto* e:highlight.controls)
        if (!e->name.empty() && e->name==name) return e;
    for (auto& line:links) if (line.name==name) return &line;
    return tip.Find(name);
}
void ResearchView::Pointer(int x,int y,bool button) {
    // Windows can issue more motion notifications for a stationary
    // pointer during a resize or focus change. Wait for actual movement.
    if (!button && x==tipX && y==tipY) return;
    tipX=tipY=-1;
    if (!Open() || !tip.visible) return;
    auto* bg=tip.Find("ttip_bg");
    if (!bg || !bg->Hit(x,y)) return;
    // The old tip owns this movement. Release it immediately so a
    // following press in the same event batch can reach the node.
    highlight.HideTooltip();
    tipX=x;
    tipY=y;
}
const Element* ResearchView::At(int x,int y) const {
    if (!Open()) return nullptr;
    if (x==tipX && y==tipY && tipX>=0) return &shield;
    for (std::size_t i=0;i<cells.size();i+=stride)
        if (!cells[i].skipHit && cells[i].Hit(x,y)) return &cells[i];
    for (auto* e:tree.Layers())
        if ((e->kind==Kind::Button || e->kind==Kind::Toggle) && !e->skipHit && e->Hit(x,y)) return e;
    return shield.Hit(x,y)?&shield:nullptr;
}
bool ResearchView::Click(const Element& e) {
    if (!e.enabled || !Open()) return true;
    for (std::size_t i=0;i<cells.size();i+=stride) {
        if (&cells[i]!=&e) continue;
        actions.AttemptResearch(1,e.name);
        return Rebuild();
    }
    for (auto& [event,list]:e.events) {
        if (event!=21 && event!=22) continue;
        for (auto& action:list) {
            if (action.name=="CloseResearchMenu") actions.CloseResearchMenu(1);
            if (action.name=="ResearchPreviousFaction" || action.name=="ResearchNextFaction") {
                ResearchNavigation navigation;
                bool ok=true;
                navigation.switchFaction=[&](bool forward){ok=Faction(forward?1:-1);};
                navigation.Faction(action.name=="ResearchNextFaction",1);
                return ok;
            }
            if (action.name=="SetResearchUnitType") {
                if (auto* button=tree.Find(e.name.c_str()))
                    if (button->kind==Kind::Toggle) SceneRadio{}.Select(*button,true,false);
                return Choose(action.argument);
            }
        }
    }
    return true;
}

void ResearchView::Hover(const Element* hover) {
    if (!Open()) return;
    std::size_t active=nodes.size();
    for (std::size_t i=0;i<nodes.size();++i)
        if (hover==&cells[i*stride]) { active=i;break; }
    if (tip.visible && (active==nodes.size() || !cells[active*stride+ResearchControls::over].visible))
        highlight.HideTooltip();
    if (!tip.visible && active<nodes.size()) {
        if (highlight.current) highlight.current->checked=false;
        ResearchRollover rollover(orders,panel,tips,highlight,definitions);
        rollover.caption=[this](const char* table,const char* key){return LOC_Fallback(captions.Text(key,table));};
        rollover.translated=[](std::string text){return LOC_Fallback(std::move(text));};
        rollover.Show(cells[active*stride]);
    }
}

bool ResearchView::Draw(PrimBatcher& batch,const Element* hover,const Element* pressed) {
    if (!Open()) return true;
    if (display.pending) {
        if (!Rebuild()) return false;
    } else if (lastBeat!=unsigned(orders.driver.mBeat)) {
        lastBeat=unsigned(orders.driver.mBeat);
        const auto points=panel.Available();
        panel.Refresh();
        if (panel.Available()!=points) {
            display.Points();
            auto current=panel.Nodes(std::string(factions[faction])+"_"+group);
            if (current.size()==nodes.size() &&
                std::equal(current.begin(),current.end(),nodes.begin(),
                           [](const Node& a,const Node& b){return a.tech==b.tech;})) {
                nodes=std::move(current);
                if (!RefreshGrid(false)) return false;
            } else if (!Rebuild()) return false;
        }
    }
    display.pending=false;
    Hover(hover);
    ScenePainter::State state{width,height,hover,pressed,{}};
    if (!painter.Draw(batch,tree,state)) return false;
    return !tip.visible || painter.Draw(batch,tip,state);
}
} // namespace Moho::ui
