#include "ResearchView.h"
#include "ResearchTabs.h"
#include "ResearchFactions.h"
#include "ResearchRefresh.h"
#include "ResearchNavigation.h"
#include "UserResearch.h"
#include <cstring>
#include "ObjectivePanel.h"
#include "ArmyVariableData.h"
#include "Localization.h"
#include "ScriptColor.h"
#include "UserOrder.h"
#include <algorithm>
#include <cmath>

namespace Moho::ui {
namespace {
constexpr const char* factions[]={"UEF","CYBRAN","ILLUMINATE"};
constexpr const char* tabs[]={"LAND","AIR","NAVAL","STRUCTURES","COMMANDER"};
constexpr unsigned stride=4;
using Node=ResearchPanel::Node;
using Grid=ResearchPanel::GridData;
std::string Lower(std::string s) {
    for (auto& c:s) if (c>='A' && c<='Z') c=char(c-'A'+'a');
    return s;
}
const std::string& Value(const std::map<std::string,std::string>& values,const char* key) {
    static const std::string empty;
    auto it=values.find(key);
    return it==values.end()?empty:it->second;
}
unsigned Tint(const Grid& grid,const Node& node) {
    using S=ResearchPanel::State;
    const char* key=node.state==S::Researched?"researched":node.state==S::Locked?"locked":
                    node.state==S::Available?"unresearched":node.state==S::Disabled?"disabled":"unavailable";
    unsigned color=~0u;
    SCR_ParseColor(Value(grid.colors,key).c_str(),color);
    return color;
}
gpg::Rect2i Rect(int x,int y,int w,int h) { return {x,y,x+w,y+h}; }
int CenterX(gpg::Rect2i rect) { return (rect.x0+rect.x1)/2; }
int CenterY(gpg::Rect2i rect) { return (rect.y0+rect.y1)/2; }
} // namespace

ResearchView::ResearchView(lua_State* state,UserOrderContext& client,ScenePainter& scenePainter)
    : L(state),orders(client),painter(scenePainter),panel(L,orders),actions(L,panel),tips(L) {}

bool ResearchView::Load(int w,int h) {
    width=w;
    height=h;
    panel.Load();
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
    shield.rect=Rect(0,0,w,h);
    return true;
}

std::string ResearchView::Local(const std::string& source) const {
    if (source.empty()) return {};
    auto translated=LOC(L,source.c_str());
    if (translated.compare(0,5,"<LOC ")==0) {
        auto pos=translated.find('>');
        if (pos!=std::string::npos) translated.erase(0,pos+1);
    }
    return translated;
}

bool ResearchView::Choose(const std::string& tab) {
    if (faction<0 || faction>=3 || (faction==2 && tab=="NAVAL")) return true;
    for (auto* category:tabs) {
        auto* e=tree.Find(("rb_"+Lower(category)).c_str());
        e->checked=tab==category;
        e->enabled=faction!=2 || std::string(category)!="NAVAL";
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
    auto index=orders.view.army;
    auto* army=index<orders.armies.size()?orders.armies[index]:nullptr;
    if (!army) return true;
    if (fromHud) actions.HudOpenResearch(1);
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

void ResearchView::StyleCell(const Node& node,Element& button,Element& icon) {
    auto& grid=panel.Grid();
    button.enabled=node.state!=ResearchPanel::State::Disabled;
    button.style.textures[0]=Value(grid.images,node.ImageKey());
    button.style.textures[1]=button.style.textures[0];
    button.style.textures[2]=Value(grid.images,node.ImageKey(true));
    icon.style.color=Tint(grid,node);
}

void ResearchView::RefreshCell(Element* button) {
    if (!button || !Open() || faction<0 || faction>=3) return;
    panel.Refresh();
    auto updated=panel.Nodes(std::string(factions[faction])+"_"+group);
    for (auto& node:updated) {
        if (node.tech!=button->name) continue;
        auto offset=std::size_t(button-cells.data());
        StyleCell(node,*button,cells[offset+1]);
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
    auto& grid=panel.Grid();
    auto origin=tree.Find("grid_frame")->rect;
    if (tip.visible) highlight.Hide();
    // Unlink borrowed controls before resize. Restore a persistent objective
    // selection only when its tech still occupies the same slot.
    highlight.controls.clear();
    highlight.current=nullptr;
    cells.resize(nodes.size()*stride);
    for (std::size_t i=0;i<nodes.size();++i) {
        const auto& node=nodes[i];
        auto x=node.Left(grid,origin.x0),y=node.Top(grid,origin.y0);
        auto& button=cells[i*stride];
        button.kind=Kind::Button;
        if (button.name!=node.tech || forced) button.checked=false;
        button.userData=int(node.id);
        button.name=node.tech;
        button.rect=Rect(x,y,grid.elementWidth,grid.elementHeight);
        auto& icon=cells[i*stride+1];
        icon.kind=Kind::Image;
        icon.name="icon_"+node.tech;
        icon.rect=Rect(x+(grid.elementWidth-grid.iconWidth)/2,y+(grid.elementHeight-grid.iconHeight)/2,
                       grid.iconWidth,grid.iconHeight);
        icon.style.textures[0]=node.icon;
        StyleCell(node,button,icon);
        auto& level=cells[i*stride+2];
        level.kind=Kind::Label;
        level.style.font=grid.levelFont;
        level.style.text=std::to_string(node.level);
        level.style.shadow=true;
        level.visible=node.level>1;
        level.rect=Rect(x+grid.levelX,y+grid.levelY,24,24);
        auto& over=cells[i*stride+3];
        over.kind=Kind::Image;
        over.name="over_"+node.tech;
        over.rect=button.rect;
        over.style.textures[0]=Value(grid.images,"over");
        over.visible=button.checked;
        if (button.checked) highlight.current=&button;
        for (auto* e:{&button,&icon,&level,&over}) highlight.controls.push_back(e);
        if (!painter.Prepare(button) || !painter.Prepare(icon) || !painter.Prepare(over) ||
            (level.visible && !painter.Prepare(level))) return false;
    }
    links.clear();
    for (std::size_t i=0;i<nodes.size();++i) {
        auto to=cells[i*stride].rect;
        for (auto& previous:nodes[i].prerequisites) {
            auto it=std::find_if(nodes.begin(),nodes.end(),[&](const Node& n){return n.tech==previous;});
            if (it==nodes.end()) continue;
            auto from=cells[std::size_t(it-nodes.begin())*stride].rect;
            int x0=CenterX(from),y0=CenterY(from),x1=CenterX(to),y1=CenterY(to);
            int length=int(std::lround(std::hypot(x1-x0,y1-y0)));
            if (!length) continue;
            auto& line=links.emplace_back();
            line.kind=Kind::Image;
            line.name=ResearchRefresh::Path(nodes[i],*it);
            line.order=500;
            line.rect=Rect((x1+x0-length)/2,(y1+y0-grid.lineHeight)/2,length,grid.lineHeight);
            line.rotation=std::atan2(float(y1-y0),float(x1-x0));
        }
    }
    lastBeat=orders.driver.mBeat;
    return RefreshGrid(true);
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
    return nullptr;
}
const Element* ResearchView::At(int x,int y) const {
    if (!Open()) return nullptr;
    for (std::size_t i=0;i<cells.size();i+=stride) if (cells[i].Hit(x,y)) return &cells[i];
    for (auto* e:tree.Layers())
        if ((e->kind==Kind::Button || e->kind==Kind::Toggle) && !e->skipHit && e->Hit(x,y)) return e;
    return &shield;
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

void ResearchView::Tooltip(const Node& node,const Element& button) {
    auto* bg=tip.Find("ttip_bg");
    int w=bg->rect.x1-bg->rect.x0,h=bg->rect.y1-bg->rect.y0;
    auto r=button.rect;
    int x=CenterX(r)-w/2,y=r.y0-h-4;
    if (y<0) y=std::min(height-h,r.y1+4);
    bg->SetRect(Rect(std::clamp(x,0,std::max(0,width-w)),std::max(0,y),w,h),true);
    auto label=[&](const char* key,std::string text,int lines=1) {
        auto* e=tip.Find(key);
        e->style.text=std::move(text);
        painter.Wrap(*e,lines);
    };
    label("ttip_cost",std::to_string(node.cost));
    label("ttip_title",Local(node.label));
    auto type=Local(node.type);
    label("ttip_type",type.empty()?type:"[ "+type+" ]");
    auto cost=panel.UsageCost(node.tech);
    tip.Find("g_usage_cost")->SetVisible(cost>=0);
    if (cost>=0) label("ttip_usage_val",std::to_string(cost));
    label("ttip_affects",Local(node.affects));
    label("ttip_descript",tips.Expand(Local(node.info)),3);
    std::string parents;
    for (auto& id:node.prerequisites) {
        auto it=std::find_if(nodes.begin(),nodes.end(),[&](const Node& n) {return n.tech==id;});
        if (it==nodes.end()) continue;
        if (!parents.empty()) parents+=" or ";
        parents+=Local(it->label);
    }
    tip.Find("g_prereq")->SetVisible(!parents.empty());
    label("ttip_prerequisite","Prerequisite: "+parents);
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
    ScenePainter::State state{width,height,hover,pressed,{}};
    std::size_t active=nodes.size();
    for (std::size_t i=0;i<nodes.size();++i)
        if (hover==&cells[i*stride]) { active=i;break; }
    if (tip.visible && (active==nodes.size() || !cells[active*stride+3].visible))
        highlight.HideTooltip();
    if (!tip.visible && active<nodes.size()) {
        if (highlight.current) highlight.current->checked=false;
        highlight.Enter(cells[active*stride]);
    }
    if (!painter.Draw(batch,tree,state) || !painter.Draw(batch,links,state) ||
        !painter.Draw(batch,cells,state)) return false;
    if (active<nodes.size()) {
        Tooltip(nodes[active],cells[active*stride]);
        return painter.Draw(batch,tip,state);
    }
    return true;
}
} // namespace Moho::ui
