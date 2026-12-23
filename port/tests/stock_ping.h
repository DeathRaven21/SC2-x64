#pragma once
#include "stock_unit_text.h"
#include "../src/moho/LuaVectorMath.h"
#include "../src/moho/MauiBitmap.h"
#include "../src/moho/MauiDraggerLua.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/UISessionLua.h"

namespace stockplay {
// The shipped command, simulation and world view scripts own tactical
// pings. Only the MAUI parent and viewport projection are player-specific.
struct PlayerPings {
    stockworld::Session& s;
    CMauiFrame* frame=nullptr;
    CMauiGroup* view=nullptr;
    std::unique_ptr<MauiDraggerLua> draggers;
    static constexpr unsigned pass=8;
    explicit PlayerPings(stockworld::Session& session):s(session) {}

    void Bind(PlayerUnitText& labels) {
        if (!labels.frame) return;
        frame=labels.frame;
        auto* L=s.L;
        auto installed=[L](const char* name) {
            lua_getglobal(L,name);
            bool present=lua_isfunction(L,-1);
            lua_pop(L,1);
            return present;
        };
        if (!installed("GetArmiesTable")) RegisterUISessionLua(L,s.orders);
        if (!installed("MATH_Lerp")) RegisterLuaVectorMath(L);
        if (!installed("InternalCreateDragger")) {
            draggers=std::make_unique<MauiDraggerLua>(L);
            stockskirmish::Script(L,"ConvertCClassToLuaClass(moho.dragger_methods)");
        }
        stockskirmish::Script(L,R"lua(
            local original=import
            local ping=original('/lua/ui/game/ping.lua')
            local record,max=ping.DisplayPing,ping.MaxMarkers
            local view=campaignGroup.Group(campaignFrame,'World pings')
            view:SetRenderPass(8)
            view:DisableHitTest()
            view.Left:Set(campaignFrame.Left)
            view.Top:Set(campaignFrame.Top)
            view.Width:Set(campaignFrame.Width)
            view.Height:Set(campaignFrame.Height)
            view.Project=playerUnitText.Project
            view._cameraName='WorldCamera'
            view._pingAnimationThreads={}
            view.Markers={}
            local views={GetWorldViews=function() return {view} end}
            local util={UIRP_PostGlow=view:GetRenderPass()}
            function util.UIFile(path) return stockTextSkin.texturesPath..path end

            local layout,dragger,button
            local function resolve(path)
                local key=string.lower(path)
                if key=='/lua/ui/uiutil.lua' then return util end
                if key=='/lua/maui/layouthelpers.lua' then return layout end
                if key=='/lua/maui/bitmap.lua' or key=='bitmap.lua' then return campaignBitmap end
                if key=='/lua/maui/dragger.lua' or key=='dragger.lua' then return dragger end
                if key=='/lua/maui/button.lua' then return button end
                if key=='/lua/maui/group.lua' then return campaignGroup end
                if key=='/lua/ui/game/worldview.lua' then return views end
                return original(path)
            end
            local function loadPanel(path,panel)
                panel=setmetatable(panel or {},{__index=_G})
                panel.import=resolve
                doscript(path,panel)
                return panel
            end
            layout=loadPanel('/lua/maui/layouthelpers.lua')
            dragger=loadPanel('/lua/maui/dragger.lua')
            button=loadPanel('/lua/maui/button.lua')
            local methods=loadPanel('/lua/ui/controls/worldview.lua').WorldView
            view.DisplayPing=methods.DisplayPing
            view.UpdatePing=methods.UpdatePing
            view.CreateCameraIndicator=methods.CreateCameraIndicator
            loadPanel('/lua/ui/game/ping.lua',ping)
            ping.MaxMarkers=max or ping.MaxMarkers
            local show=ping.DisplayPing
            function ping.DisplayPing(data)
                record(data)
                return show(data)
            end
            playerPings=view
        )lua");
        lua_getglobal(L,"playerPings");
        view=dynamic_cast<CMauiGroup*>(CScriptObject::Find(L,-1));
        lua_pop(L,1);
        Require(view && view->mRootFrame==frame && view->mRenderPass==pass,"Ping viewport");
    }
    bool Active() const { return view && !view->mChildren.empty(); }
    ScopedWeakPtr<IMauiDragger> drag;
    ScopedWeakPtr<CScriptObject> origin;
    bool Captured() const { return drag.Get() && drag.Get()==MAUI_GetDragger(); }
    bool Owns(CMauiControl* control) const {
        return view && control && control->mParent==view;
    }
    bool Arrow(CMauiControl* control) const {
        return Owns(control) && !control->IsHitTestDisabled() && !control->IsHidden();
    }
    bool Hit(int x,int y) const {
        return Active() && !s.frameServices.uiHidden && Arrow(frame->Pick(float(x),float(y)));
    }
    ~PlayerPings() { Cancel(); }
    void Cancel() {
        if (Captured()) {
            MAUI_SetDragger(frame,nullptr,nullptr);
            frame->CapturePointer(false);
        }
        drag.Set(nullptr);
        origin.Set(nullptr);
        if (!MAUI_GetDragger() && Owns(MauiFrameInput::HoveredControl())) {
            MauiMouseEvent leave{MauiMouseMessage::Motion,-1,-1};
            frame->Input().HandleMouse(leave,{});
        }
    }
    bool Pointer(Window::Input m,bool enabled) {
        if (!frame || (!Active() && !Captured())) return false;
        if (MAUI_GetDragger() && !Captured()) return false;
        if (m.type==WM_MOUSELEAVE) {
            if (Owns(MauiFrameInput::HoveredControl())) {
                MauiMouseEvent leave{MauiMouseMessage::Motion,-1,-1};
                frame->Input().HandleMouse(leave,{});
            }
            return false;
        }
        MauiMouseMessage type;
        switch (m.type) {
        case WM_MOUSEMOVE: type=MauiMouseMessage::Motion;break;
        case WM_LBUTTONDOWN: type=MauiMouseMessage::LeftDown;break;
        case WM_LBUTTONDBLCLK: type=MauiMouseMessage::LeftDClick;break;
        case WM_LBUTTONUP: type=MauiMouseMessage::LeftUp;break;
        case WM_RBUTTONDOWN: type=MauiMouseMessage::RightDown;break;
        case WM_RBUTTONDBLCLK: type=MauiMouseMessage::RightDClick;break;
        case WM_RBUTTONUP: type=MauiMouseMessage::RightUp;break;
        case WM_MBUTTONDOWN: type=MauiMouseMessage::MiddleDown;break;
        case WM_MBUTTONDBLCLK: type=MauiMouseMessage::MiddleDClick;break;
        case WM_MBUTTONUP: type=MauiMouseMessage::MiddleUp;break;
        default:return false;
        }
        int x=short(LOWORD(m.point)),y=short(HIWORD(m.point));
        const bool over=enabled && Hit(x,y);
        const bool held=Captured();
        if (!over && !held) {
            if (Owns(MauiFrameInput::HoveredControl())) Cancel();
            return false;
        }
        const auto state=LOWORD(m.key);
        MauiMouseEvent event{type,over?x:-1,over?y:-1,bool(state&MK_LBUTTON),
            bool(state&MK_MBUTTON),bool(state&MK_RBUTTON),bool(state&MK_CONTROL),bool(state&MK_SHIFT)};
        if (held && (event.ButtonDown() || event.ButtonDClick())) return true;
        frame->Input().HandleMouse(event,{});
        if (event.ButtonDown() || event.ButtonDClick()) {
            drag.Set(MAUI_GetDragger());
            origin.Set(MauiFrameInput::HoveredControl());
        }
        if (held && !Captured()) {
            frame->CapturePointer(false);
            origin.Set(nullptr);
        }
        return true;
    }
    void Advance(PlayerUnitText& labels,float elapsed) {
        // CampaignPlayer advances the same frame. A skirmish needs only
        // one tick even when both labels and tactical pings are present.
        if (Active() && !labels.campaign) frame->OnFrame(elapsed);
        else labels.Advance(elapsed);
        if (Captured()) {
            auto* control=static_cast<CMauiControl*>(origin.Get());
            if (s.frameServices.uiHidden || !Arrow(control)) Cancel();
        }
    }
    void DrawControls(PrimitiveBatch& batch) {
        if (!Active() || s.frameServices.uiHidden) return;
        frame->Invalidate();
        frame->RebuildDrawOrder();
        frame->DrawControls(batch,pass);
    }
    void Draw(PrimBatcher& batch) {
        if (!Active() || s.frameServices.uiHidden) return;
        batch.Select("TAlphaBlendLinearSampleNoDepth");
        ui::SceneDisplay::SetProjection(batch,width,height);
        DrawControls(batch);
        batch.Flush();
    }
};
} // namespace stockplay