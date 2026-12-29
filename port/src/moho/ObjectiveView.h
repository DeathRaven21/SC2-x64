#pragma once
#include "ObjectivePanel.h"
#include "UISceneDraw.h"
#include "UISceneLabel.h"
#include "UISceneScripts.h"

namespace Moho::ui {
class ResearchView;

// PC player binding. All controls belong to the two scenes and all
// objective values belong to the user session. Destroy before its VM.
class ObjectiveView {
    ScenePainter& painter;
    SceneScripts scripts;
    Scene screen,status;
    ObjectiveResearch jump;
    ObjectivePanelHost host;
    ObjectivePanel panel;
    ResearchView* research=nullptr;
    std::map<std::string,ObjectiveAction,std::less<>> aliases;
    Element* hovered=nullptr;
    Element *description=nullptr,*scroll=nullptr,*capture=nullptr;
    SceneLabel text;
    bool onScroll=false;
    void LayoutText();
    int width=0,height=0;
    std::string error;
    bool Dispatch(Element&,int type,int button);
    void Prepare(Element&);
    bool Handles(const Element&) const;
    void Hover(const Element*);
    Element* Button(const Element*) const;
public:
    ObjectiveView(lua_State*,ObjectiveHud&,ScenePainter&);
    void BindTooltip(ObjectiveTooltip& tip) { host.tooltip=&tip; }
    void Resize(int width,int height);
    bool Load(int width,int height,CameraImpl* worldCamera,ResearchView*);
    const Element* At(int x,int y) const;
    const Element* Find(const char*) const;
    bool Click(const Element&,bool right);
    void ScrollPointer(const Element* hit,const MauiEvent&,ID3DDeviceResources&);
    // A player's update loop may advance many times between two paints.
    // The combined Tick/Draw forms are also used by individual scene tests.
    void Advance(float elapsed,bool hidden,bool blocked);
    bool Paint(PrimBatcher&,const Element* hover,const Element* pressed);
    void Tick(const Element* hover,float elapsed,bool hidden=false,bool blocked=false);
    bool Draw(PrimBatcher&,const Element* hover,const Element* pressed,float elapsed,
              bool hidden=false,bool blocked=false);
    const std::string& Error() const { return error.empty()?painter.Error():error; }
};
} // namespace Moho::ui