#include "MauiCursorUI.h"
#include "D3DResources.h"
#include "PrimBatcher.h"
#include "STIMap.h"
#include "UnitOverlay.h"
#include "UserWorldInput.h"
#include "gpg/LuaChunk.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Restore {
    lua_State* L;
    int top=lua_gettop(L);
    ~Restore() { lua_settop(L,top); }
};
constexpr const char* install=R"lua(
    local pointer=import('/lua/ui/uiutil.lua').CreateCursor()
    SetCursor(pointer)
    pointer:UseQuadCursor(true)
)lua";
} // namespace

MauiCursorUI::MauiCursorUI(ID3DDeviceResources& resources,draw::UnitOverlay& hud)
    : mHud(hud),mHost(resources) {}

bool MauiCursorUI::Error(lua_State* L) {
    auto* message=lua_tostring(L,-1);
    mError=message?message:"Cursor script failed";
    return false;
}

bool MauiCursorUI::Attach(CScriptObject& widget,UserWorldInput& input,UserWorldView& view,
                          WorldOrderServices& services,WorldCursorState& state,
                          const char* setup,UserOrderContext* orders) {
    auto* L=widget.Table().State();
    if (!L || mLua) {
        mError="Cursor requires an attached view and an unused binding";
        return false;
    }
    Restore stack{L};
    mHost.controller=services.controller;
    auto cursor=std::make_unique<MauiCursorLua>(L,mHost);
    auto world=std::make_unique<WorldCursorLua>(widget,input,view,services,state,orders);
    world->decals=std::make_unique<ScriptedDecalLua>(L,[&input,&state,&services](draw::Point2 point) {
        if (state.terrain) return state.terrain(point);
        if (!input.selection.camera || !services.map) throw LuaRuntimeError("WorldCamera not available");
        return services.map->TraceHeightField(input.selection.camera->ScreenRay(point));
    });
    LuaObject step;
    if (setup) {
        if (gpg::LoadLuaChunk(L,setup,"@cursor_setup") || lua_pcall(L,0,1,0)) return Error(L);
        if (lua_isfunction(L,-1)) step=LuaObject(L,-1);
        lua_pop(L,1);
    }
    // The stock uimain calls UIUtil.CreateCursor and then SetCursor. The
    // offscreen path uses the same quad submission as UseQuadCursor(true).
    if (gpg::LoadLuaChunk(L,install,"@cursor_install") || lua_pcall(L,0,0,0)) return Error(L);
    if (!cursor->Current() || !cursor->Current()->mTexture) {
        mError="Missing default cursor texture";
        return false;
    }
    mStep=step;
    mLua=std::move(cursor);
    mWorld=std::move(world);
    mError.clear();
    return true;
}

bool MauiCursorUI::Advance(float seconds,bool worldHover) {
    if (!mWorld) return false;
    auto* L=mWorld->widget.Table().State();
    Restore stack{L};
    mHost.controller=mWorld->services.controller;
    if (mStep.Push()) {
        lua_pushnumber(L,seconds);
        // Only a free PC pointer can cross between the map and a HUD
        // control while remaining inside the same application window.
        const auto& mouse=mWorld->input.mouse;
        const bool pcPointer=!mHost.controller && mouse.inside && !mouse.captured;
        if (pcPointer) lua_pushboolean(L,worldHover);
        if (lua_pcall(L,pcPointer?2:1,0,0)) return Error(L);
    }
    if (!worldHover) {
        if (auto* cursor=Current()) cursor->ResetToDefault();
        return true;
    }
    if ((mHost.controller || mWorld->input.mouse.inside) && !mWorld->input.mouse.captured && !mWorld->Update()) {
        mError="World view OnUpdateCursor failed";
        return false;
    }
    return true;
}

bool MauiCursorUI::Draw(const draw::Camera& camera,draw::Point2 pointer) {
    auto* cursor=Current();
    if (!cursor || (!mWorld->input.mouse.inside && !mHost.controller)) return true;
    auto w=camera.size.x,h=camera.size.y;
    if (!(w>0 && h>0)) return false;
    MauiPointer point;
    point.screen=pointer;
    if (mHost.controller) {
        auto p=mWorld->state.current.feedback;
        point.world=draw::Point2{p.x,p.y};
    }
    point.blocksCancel=mWorld->input.pad.BlocksCancel();
    auto& batch=mHud.Primitives();
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    if (batch.Programs().Program()<0) return false;
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {-1-(1+2*camera.origin.x)/w,1+(1+2*camera.origin.y)/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    cursor->Draw(batch,point,[&](const CursorSheet& sheet){ batch.SetSheet(sheet); });
    batch.Flush();
    return true;
}
} // namespace Moho
