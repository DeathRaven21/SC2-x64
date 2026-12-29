#include "TransmissionView.h"
#include "PrimBatcher.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
constexpr const char* names[]{"DisplayPIP","PreloadPIP"};
} // namespace

TransmissionView::TransmissionView(lua_State* L,ScenePainter& shared,MauiMovieHost* movies)
    : painter(shared),hud(host) {
    host.lua=L;
    host.movies=movies;
}

void TransmissionView::Resize(int w,int h) {
    width=w;
    height=h;
    panel.Arrange(w,h);
}

bool TransmissionView::Load(int w,int h) {
    if (hud.scene) return false;
    width=w;
    height=h;
    host.load=[this](const char*,const char* name)->Scene* {
        return painter.Load(panel,host.lua,name,width,height)?&panel:nullptr;
    };
    host.layout=[this](Element& e,SceneLabel& label) {
        if (!painter.Layout(e,label)) error=painter.Error();
    };
    if (!hud.Initialize() || !hud.head || !hud.movie) {
        if (painter.Error().empty()) error="Missing hud_pip speaker, name or dialogue control";
        return false;
    }
    return true;
}

void TransmissionView::Register() {
    if (bound) return;
    auto* L=host.lua;
    for (unsigned i=0;i<2;++i) {
        lua_getglobal(L,names[i]);
        prior[i]=LuaObject(L,-1);
        lua_pop(L,1);
    }
    hud.Register(L);
    for (unsigned i=0;i<2;++i) {
        lua_getglobal(L,names[i]);
        installed[i]=LuaObject(L,-1);
        lua_pop(L,1);
    }
    bound=true;
}

TransmissionView::~TransmissionView() {
    if (!bound) return;
    auto* L=host.lua;
    for (unsigned i=0;i<2;++i) {
        int top=lua_gettop(L);
        lua_getglobal(L,names[i]);
        if (installed[i].Push() && lua_rawequal(L,-1,-2) && prior[i].Push())
            lua_setglobal(L,names[i]);
        lua_settop(L,top);
    }
}

void TransmissionView::Tick(float elapsed) {
    hud.Tick(elapsed);
    if (Visible() && panel.active) {
        hud.text.Update(elapsed);
        if (hud.movie) hud.movie->Update();
    }
}

bool TransmissionView::Draw(PrimBatcher& batch) {
    if (!Visible()) return true;
    ScenePainter::State state{width,height,nullptr,nullptr,[&](const Element& e) {
        if (hud.movie && &e==&hud.movie->node) hud.movie->Draw(batch);
        return true;
    }};
    return error.empty() && painter.Draw(batch,panel,state,hud.dialog,&hud.text);
}
} // namespace Moho::ui
