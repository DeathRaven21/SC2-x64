#pragma once
#include "TransmissionHud.h"
#include "LuaObject.h"
#include "UISceneDraw.h"
#include <array>

namespace Moho::ui {
// Own this alongside the other player panels. The shared painter, Lua
// state and movie services must outlive this view.
class TransmissionView {
    ScenePainter& painter;
    Scene panel;
    TransmissionHost host;
    TransmissionHud hud;
    std::array<LuaObject,2> prior,installed;
    int width=0,height=0;
    bool bound=false;
    std::string error;
public:
    TransmissionView(lua_State*,ScenePainter&,MauiMovieHost*);
    ~TransmissionView();
    void Resize(int width,int height);
    bool Load(int w,int h);
    void Register();
    void Tick(float elapsed);
    bool Draw(PrimBatcher&);
    bool Visible() const { return panel.visible && hud.scene; }
    void SetVisible(bool show) { hud.SetVisible(show); }
    const std::string& Error() const { return error.empty()?painter.Error():error; }
    TransmissionHost& Services() { return host; }
    const TransmissionHud& State() const { return hud; }
};
} // namespace Moho::ui
