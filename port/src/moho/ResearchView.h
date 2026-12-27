#pragma once
#include "ResearchActions.h"
#include "ResearchTooltip.h"
#include "ResearchHover.h"
#include "ResearchDisplay.h"
#include "UISceneDraw.h"
#include "UISceneScripts.h"

namespace Moho::ui {
struct ObjectiveResearch;

// The two BDF scenes supply the window and tooltip. Connections and node
// controls are generated from the active army's layout and research state.
class ResearchView {
    lua_State* L;
    UserOrderContext& orders;
    ScenePainter& painter;
    ResearchPanel panel;
    ResearchActions actions;
    ResearchTooltip tips;
    LuaObject definitions;
    SceneScripts captions;
    Scene tree,tip;
    int width=0,height=0,faction=-1;
    std::string group="LAND",error;
    std::vector<ResearchPanel::Node> nodes;
    std::vector<Element> cells,links;
    Element shield;
    unsigned lastBeat=~0u;
    ResearchHover highlight;
    ResearchDisplay display;
    void RefreshCell(Element*);
    bool RefreshGrid(bool links);
    bool Rebuild(const std::string* forced=nullptr);
    bool Faction(int direction);
    bool Choose(const std::string&);
    bool Fail(const std::string& message) { error=message;return false; }
public:
    ResearchView(lua_State*,UserOrderContext&,ScenePainter&);
    bool Load(int w,int h);
    void SetSound(std::function<void(const std::string&)> play) { actions.sound=std::move(play); }
    bool Open() const { return actions.Open(); }
    bool Toggle(bool fromHud=false);
    void Close() { actions.Close(); }
    bool Click(const Element&);
    void Hover(const Element*);
    void BindObjectives(ObjectiveResearch&);
    const Element* At(int x,int y) const;
    const Element* Find(const char*) const;
    bool Draw(PrimBatcher&,const Element* hover,const Element* pressed);
    const std::string& Error() const { return error.empty()?painter.Error():error; }
    int Available() const { return panel.Available(); }
    unsigned Nodes() const { return unsigned(nodes.size()); }
    unsigned Links() const { return unsigned(links.size()); }
    const std::string& Group() const { return group; }
    bool LastPurchase() const { return actions.LastPurchase(); }
};
} // namespace Moho::ui
