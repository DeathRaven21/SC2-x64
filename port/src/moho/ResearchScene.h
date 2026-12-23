#pragma once
#include "ResearchActions.h"
#include "ResearchDisplay.h"
#include "ResearchFactions.h"
#include "ResearchHover.h"
#include "ResearchNavigation.h"
#include "ResearchTabs.h"
#include "ResearchTooltip.h"
#include "UISceneBindings.h"

namespace Moho::ui {
class SceneRuntime;
struct ObjectiveController;
struct ResearchSceneHost {
    bool controller=false;
    SceneActions* actions=nullptr;
    SceneTextures* textures=nullptr;
    SceneTransitions transitions;
    SceneRadio radio;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove;
    std::function<void(Element&)> rollover;
    std::function<void()> close;
    ObjectiveController* input=nullptr;
    Element* world=nullptr;
    std::function<void(bool)> allowInput,hudMap;
    std::function<void()> endCommand,hideObjective,prices;
    void Attach(SceneRuntime&);
};

// A session owns the two scenes, the action registration and references to
// the scripts. The script state, client and scene stack outlive this object.
class ResearchScene {
    lua_State* L;
    UserOrderContext& orders;
    ResearchSceneHost& host;
    LuaObject definitions,layout,initial;
    bool initialized=false,ready=false,restoreSecondary=false;
    std::vector<Element> cells,wires;
    void Read();
    bool Handle(unsigned,Element&,const MauiEvent&,const std::string&);
    void Switch(bool forward);
    void Rollover(Element&);
public:
    ResearchPanel panel;
    ResearchActions actions;
    ResearchTooltip tips;
    ResearchHover hover;
    ResearchDisplay display;
    ResearchNavigation navigation;
    ResearchTabs tabs;
    ResearchFactions factions;
    LayerList lines;
    Element* gridFrame=nullptr;
    ResearchScene(lua_State*,UserOrderContext&,ResearchSceneHost&);
    ~ResearchScene();
    bool Initialize();                                                         // 0xbf88b0
    void Shutdown();                                                           // 0xbfa710
    void InitialTooltip();                                                      // 0xbfff80
    void Rebuild(const std::string* forced=nullptr);                            // 0xbfb400
    void Refresh();                                                            // 0xbfaa30
    void Show(bool requested);                                                 // 0xbfa7c0
    void Open();                                                               // 0xbfaeb0
    LuaObject Definitions() const { return definitions; }                       // 0xbf80c0
    LuaObject Initial() const { return initial; }                               // 0xbf8140
};
} // namespace Moho::ui
