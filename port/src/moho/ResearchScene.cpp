#include "ResearchScene.h"
#include "LanguageSettings.h"
#include "LuaTable.h"
#include "ObjectivePanel.h"
#include "ResearchControls.h"
#include "ResearchRefresh.h"
#include "ResearchRollover.h"
#include "UISceneConsole.h"
#include "UserFrame.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
constexpr const char* names[]{"CloseResearchMenu","JoystickButtonHandler","JoystickNavHandler",
    "SetResearchUnitType","AttemptResearch","ResearchRollover","ResearchRolloff",
    "ResearchPreviousFaction","ResearchNextFaction"};
constexpr const char* factionNames[]{"UEF","CYBRAN","ILLUMINATE"};
constexpr const char* keys[]{"up_researched","down_researched","up_unresearched","down_unresearched",
    "up_unavailable","down_unavailable","up_locked","down_locked","over","disabled"};
constexpr auto treeAlias="research",tipAlias="research_tip";
constexpr auto gridPath="/lua/ui/game/research/research_grid.lua";

LuaObject ImportGrid(lua_State* L) {
    struct Guard { lua_State* L;int top;~Guard(){lua_settop(L,top);} } guard{L,lua_gettop(L)};
    lua_getglobal(L,"import");
    lua_pushstring(L,gridPath);
    if (lua_pcall(L,1,1,0)) {
        auto* reason=lua_tostring(L,-1);
        throw LuaRuntimeError(reason?reason:gridPath);
    }
    if (!lua_istable(L,-1)) throw LuaRuntimeError(gridPath);
    lua_getfield(L,-1,"research_grid");
    if (!lua_istable(L,-1)) throw LuaRuntimeError(gridPath);
    return {L,-1};
}
void QueueIcon(SceneTextures& textures,const LuaObject& item,const std::string& iconKey) {
    auto icon=LuaRawField(item,iconKey.c_str());
    if (LuaIsNil(icon)) icon=LuaRawField(item,"icon");
    if (!icon.Push()) return;
    auto* L=icon.State();
    auto* name=lua_tostring(L,-1);
    if (name) textures.Queue(name);
    lua_pop(L,1);
}
} // namespace

void ResearchSceneHost::Attach(SceneRuntime& runtime) {
    actions=&runtime.actions;
    textures=&runtime.textures;
    radio.BindTextures(runtime.host.device,textures);
    radio.dispatch=[&runtime](Element& element,const MauiEvent& e) {
        return runtime.ticks.Dispatch(element,e);
    };
    radio.actions=runtime.actions.Sink();
    load=[&runtime](const char* alias,const char* file){return runtime.stack.Load(alias,file);};
    remove=[&runtime](const char* alias){runtime.stack.Remove(alias);};
}

ResearchScene::ResearchScene(lua_State* state,UserOrderContext& client,ResearchSceneHost& services)
    : L(state),orders(client),host(services),panel(state,orders),actions(state,panel),tips(state) {
    display.focus=[this]{return orders.player?orders.player->Army(orders.view.army):nullptr;};
    display.controls=&hover.controls;
    display.refresh=[this](Element* target) {
        if (!target) return;
        auto slot=std::find_if(cells.begin(),cells.end(),[target](Element& e){return &e==target;});
        if (slot==cells.end()) return;
        auto index=std::size_t(slot-cells.begin())/ResearchControls::stride;
        for (auto& node:panel.Nodes(tabs.Layout())) {
            if (node.tech==target->name) {
                ResearchControls::Style(cells,index,node,panel.Grid());
                break;
            }
        }
    };
    navigation.focus=[this](Element* e) {
        navigation.focused=e;
        if (auto* input=host.input) {
            input->current=e;
            if (input->focus) input->focus(e);
        }
    };
    navigation.tooltip=[this]{InitialTooltip();};
    tabs.rebuild=navigation.rebuild=[this]{Rebuild();};
    tabs.refreshTooltip=[this]{if (navigation.tooltip) navigation.tooltip();};
    navigation.switchFaction=[this](bool forward){Switch(forward);};
    navigation.purchase=[this](Element& button){actions.AttemptResearch(1,button.name);};
    navigation.close=[this] { Show(false); if (host.close) host.close(); };
}

ResearchScene::~ResearchScene() { Shutdown(); }

void ResearchScene::Read() {
    definitions=ResearchPanel::ReadScript(L,"/lua/sim/Research.lua","ResearchDefinitions");
    layout=ResearchPanel::ReadScript(L,"/lua/ui/game/research/research_layout.lua","research_layout");
    tips.Load();
    auto iconKey="icon_"+LanguageSettings::Get().GetLanguageId();
    if (host.textures) for (LuaTableIterator group(layout);group;++group)
        for (LuaTableIterator item(group.Value());item;++item)
            QueueIcon(*host.textures,item.Value(),iconKey);
    auto grid=ImportGrid(L);
    initial=LuaRawField(grid,"initial_research");
    panel.LoadLayout(definitions,layout,ResearchPanel::ReadGrid(grid,host.controller),iconKey);
    gridFrame=hover.tree->Find("grid_frame");
    tabs.background=hover.tree->Find("bg");
    if (host.textures) {
        auto& images=panel.Grid().images;
        for (auto key:keys) {
            auto it=images.find(key);
            if (it!=images.end()) host.textures->Queue(it->second);
        }
        host.textures->Queue("/textures/ui/common/360/hd/ingame/research/line.dds");
    }
}

bool ResearchScene::Initialize() {
    if (initialized) return true;
    if (!host.load || !host.actions) return false;
    actions.Close();
    actions.SetLocked(false);
    navigation.open=ready=restoreSecondary=false;
    factions={};
    tabs.category="LAND";
    tabs.faction.clear();
    tabs.controller=navigation.controller=hover.controller=host.controller;
    tabs.radio=navigation.radio=host.radio;
    hover.transitions=host.transitions;
    hover.tree=host.load(treeAlias,"research_tree");
    if (!hover.tree) return false;
    try {
        if (!host.controller) {
            hover.tip=host.load(tipAlias,tipAlias);
            if (!hover.tip) { Shutdown();return false; }
            hover.transitions.SetVisible(*hover.tip,false);
        }
        hover.transitions.SetVisible(*hover.tree,false);
        display.tree=tabs.tree=navigation.tree=hover.tree;
        Read();
        initialized=true;
        for (unsigned i=0;i<sizeof names/sizeof *names;++i) {
            host.actions->Bind(names[i],[this,i](Element& node,const MauiEvent& e,const std::string& arg) {
                return Handle(i,node,e,arg);
            });
        }
        display.Attach();
        if (auto* land=hover.tree->Find("rb_land")) {
            land->checked=true;
            auto* group=static_cast<Element*>(land->parent);
            if (group && group->kind==Kind::RadioGroup) tabs.radio.Changed(*group,*land);
            tabs.radio.Refresh(*land);
        }
        navigation.previous=navigation.next=false;
        navigation.dirty=true;
        return true;
    } catch (...) {
        Shutdown();
        throw;
    }
}

void ResearchScene::Shutdown() {
    if (!hover.tree) return;
    display.Unsubscribe();
    ResearchControls(*hover.tree,cells,wires,hover.controls).Clear();
    lines.clear();
    if (initialized) for (unsigned i:{1,2,0,3,4,5,6,7,8}) host.actions->Unbind(names[i]);
    initialized=navigation.open=ready=restoreSecondary=false;
    if (host.remove) { host.remove(treeAlias);host.remove(tipAlias); }
    display.tree=tabs.tree=navigation.tree=hover.tree=hover.tip=nullptr;
    hover.current=navigation.focused=gridFrame=tabs.background=nullptr;
    actions.Close();
}

void ResearchScene::Rollover(Element& node) {
    if (host.rollover) {
        host.rollover(node);
        return;
    }
    ResearchRollover rollover(orders,panel,tips,hover,definitions);
    if (auto* runtime=SceneRuntime::Current())
        rollover.caption=[runtime](const char* table,const char* key){return runtime->scripts.Text(key,table);};
    rollover.Show(node);
}

void ResearchScene::InitialTooltip() {
    if (!hover.tree) return;
    ResearchControls build(*hover.tree,cells,wires,hover.controls);
    build.focus=navigation.focus;
    build.Initial(panel.Grid(),tabs.Layout(),[this](Element& node){Rollover(node);});
}

void ResearchScene::Rebuild(const std::string* forced) {
    if (!hover.tree || !navigation.open) return;
    hover.current=nullptr;
    ResearchControls build(*hover.tree,cells,wires,hover.controls);
    build.lines=&lines;
    build.focus=navigation.focus;
    build.Build(panel,panel.Nodes(tabs.Layout(forced)),true,navigation.dirty);
}

void ResearchScene::Refresh() {
    ready=true;
    auto* army=display.focus();
    if (!hover.tree || !army || army->mResearchSpent) return;
    int previous=panel.Available();
    panel.Refresh();
    if (panel.Available()!=previous) {
        display.Points();
        if (host.prices) host.prices();
        else if (navigation.open) {
            auto nodes=panel.Nodes(tabs.Layout());
            ResearchRefresh update(nodes,panel.Grid());
            update.lookup=[this](const std::string& name){return hover.tree->Find(name.c_str());};
            update.Prices(true);
        }
    }
}

void ResearchScene::Show(bool requested) {
    if (!hover.tree || !ready) return;
    // Input state follows the request even if the HUD or script blocks display.
    if (host.allowInput) host.allowInput(!requested);
    auto* input=host.input;
    if (input) input->navigation=requested;
    bool visible=requested && !actions.viewBlocked && !actions.Locked();
    if (visible && host.endCommand) host.endCommand();
    hover.transitions.SetVisible(*hover.tree,visible);
    if (host.controller) {
        navigation.focused=visible?hover.tree->Find("rg_unit_type"):host.world;
        if (input) {
            input->current=navigation.focused;
            if (input->focus) input->focus(input->current);
            if (input->gestures) input->gestures(!visible);
        }
        if (host.hudMap) host.hudMap(!visible);
        if (input) {
            if (visible && input->secondaryActive) restoreSecondary=true;
            input->secondaryAllowed=!visible;
            if (restoreSecondary && input->secondary) {
                input->secondaryActive=!visible;
                hover.transitions.SetVisible(*input->secondary,!visible && !actions.viewBlocked);
            }
        }
        if (!visible) restoreSecondary=false;
    } else if (!visible) {
        if (hover.tip) hover.transitions.SetVisible(*hover.tip,false);
        hover.Clear(nullptr);
    }
    if (visible) {
        display.Points();
        if (host.hideObjective) host.hideObjective();
    }
    navigation.open=actions.mOpen=visible;
}

void ResearchScene::Open() {
    if (!hover.tree) return;
    Show(true);
    if (auto* army=display.focus()) {
        display.Attach();
        unsigned i=unsigned(army->mVariable.mFaction);
        if (i<3) {
            factions.current=int(i);
            tabs.faction=factionNames[i];
        }
    }
    factions.Collect(orders);
    factions.Groups(*hover.tree);
    if (auto* logo=factions.Logo(*hover.tree)) if (tabs.refreshImage) tabs.refreshImage(*logo);
    display.Points();
    if (navigation.rebuild) navigation.rebuild();
    if (host.controller && navigation.tooltip) navigation.tooltip();
}

void ResearchScene::Switch(bool forward) {
    factions.Collect(orders);
    factions.Groups(*hover.tree);
    factions.Cycle(forward);
    if (factions.current>=0 && factions.current<3)
        tabs.faction=factionNames[factions.current];
    if (auto* logo=factions.Logo(*hover.tree)) if (tabs.refreshImage) tabs.refreshImage(*logo);
    navigation.dirty=true;
}

bool ResearchScene::Handle(unsigned index,Element& node,const MauiEvent& event,const std::string& arg) {
    switch (index) {
    case 0:
        if (host.controller?(event.type!=MET_JoystickButtonRelease || event.button!=EMJB_B):
                event.keyCode!=1) return false;
        navigation.close();
        return true;
    case 1: return navigation.Button(node,event);
    case 2: return navigation.Analog(node,event);
    case 3: return tabs.SetResearchUnitType(arg);
    case 4:
        if (!host.controller && event.keyCode!=1) return false;
        return actions.AttemptResearch(1,arg);
    case 5:
        Rollover(node);
        return true;
    case 6: return hover.HideTooltip();
    case 7: case 8: return navigation.Faction(index==8,event.keyCode);
    default: return false;
    }
}
} // namespace Moho::ui
