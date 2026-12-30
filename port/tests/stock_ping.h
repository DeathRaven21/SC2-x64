#pragma once
#include "stock_unit_text.h"
#include "../src/moho/MauiEdit.h"
#include "../src/moho/MauiEditLua.h"
#include "../src/moho/LuaVectorMath.h"
#include "../src/moho/MauiBitmap.h"
#include "../src/moho/MauiDraggerLua.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/MauiInputCapture.h"
#include "../src/moho/MauiInputLua.h"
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

    // Same projection as the PC UnProject binding (0xc2a3f0). The MAUI
    // parent here is a group, so the player supplies its world camera.
    static int UnProject(lua_State* L) {
        auto* camera=CameraList::Get().Find("WorldCamera");
        if (!camera) { lua_pushnil(L);return 1; }
        const auto p=SCR_ReadVector2(LuaObject(L,2));
        SCR_VectorObject(L,camera->ScreenToWorld(p,true)).PushArgument(L);
        return 1;
    }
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
        if (!s.launch.replay && !installed("AddInputCapture")) MAUI_RegisterInputMethods(L);
        if (!s.launch.replay && !installed("InternalCreateEdit")) {
            MAUI_RegisterEditMethods(L);
            stockskirmish::Script(L,"ConvertCClassToLuaClass(moho.edit_methods)");
        }
        lua_getglobal(L,"playerUnitText");
        lua_pushcfunction(L,ani_lua::Invoke<UnProject>);
        lua_setfield(L,-2,"UnProject");
        lua_pop(L,1);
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
            local util={UIRP_PostGlow=view:GetRenderPass(),bodyFont=stockTextSkin.bodyFont,
                        CreateText=playerUnitText.CreateControlText}
            function util.UIFile(path) return stockTextSkin.texturesPath..path end

            local layout,dragger,button,edit
            local function resolve(path)
                local key=string.lower(path)
                if key=='/lua/ui/uiutil.lua' then return util end
                if key=='control.lua' then return __modules['/lua/maui/control.lua'] end
                if key=='/lua/maui/edit.lua' and edit then return edit end
                if key=='/lua/maui/text.lua' then return {Text=stockText} end
                if key=='/lua/ui/game/borders.lua' then return {GetMapGroup=function() return view end} end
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
            if not SessionIsReplay() then edit=loadPanel('/lua/maui/edit.lua') end
            -- Initialize the skin helpers lazily. Their layout setter must
            -- leave this player's selection and preferences untouched.
            local quick
            local function dialogUI()
                if quick then return end
                local profile={}
                local prefs={GetFromCurrentProfile=function(k) return profile[k] end,
                             SetToCurrentProfile=function(k,v) profile[k]=v end}
                local api=setmetatable({},{__index=_G})
                function api.import(path)
                    local key=string.lower(path)
                    if key=='/lua/user/prefs.lua' then return prefs end
                    if key=='/lua/maui/text.lua' or key=='/lua/ui/skins/skins.lua' then return __modules[key] end
                    if key=='/lua/ui/skins/layouts.lua' then return loadPanel(key) end
                    if key=='/lua/maui/multilinetext.lua' or key=='/lua/maui/scrollbar.lua'
                        or key=='/lua/maui/border.lua' or key=='/lua/maui/cursor.lua' then return {} end
                    return resolve(path)
                end
                api.GetFrame=ping.GetFrame
                function api.GetNumRootFrames() return 1 end
                function api.IsXbox() return false end
                function api.SelectUnits(list) assert(not list) end
                doscript('/lua/ui/uiutil.lua',api)
                api.SetCurrentSkin('uef')
                for _,key in {'SkinnableFile','CreateDialogBrackets','CreateButtonStd','SetupEditStd',
                              'buttonFont','bodyFont','fontColor','GetCursor'} do
                    util[key]=api[key]
                end
                quick=api.QuickDialog
            end
            -- Keep the warning in the same pass as NamePing. A restored
            -- player may already be at the limit before the first edit.
            function util.QuickDialog(_,...)
                dialogUI()
                return quick(view,...)
            end
            util.GetCursor=original('/lua/ui/uiutil.lua').GetCursor
            local methods=loadPanel('/lua/ui/controls/worldview.lua',{UnProject=playerUnitText.UnProject}).WorldView
            view.DisplayPing=methods.DisplayPing
            view.UpdatePing=methods.UpdatePing
            view.ShowPings=methods.ShowPings
            view.CreateCameraIndicator=methods.CreateCameraIndicator
            function ping.GetFrame(i) if i==0 then return campaignFrame end end
            loadPanel('/lua/ui/game/ping.lua',ping)
            local open=ping.NamePing
            function ping.NamePing(...)
                dialogUI()
                return open(...)
            end
            ping.MaxMarkers=max or ping.MaxMarkers
            -- DoPing already checks SessionIsReplay. A named marker
            -- can also send an edit directly from its drag callback.
            local update=ping.UpdateMarker
            function ping.UpdateMarker(data)
                if not SessionIsReplay() then return update(data) end
            end
            local function protectMarkers()
                if not SessionIsReplay() then return end
                for _,owned in view.Markers do
                    for _,group in owned do group.Marker:DisableHitTest() end
                end
            end
            local prior=world.ShowPings
            function world:ShowPings(show)
                prior(self,show)
                view:ShowPings(show)
                protectMarkers()
            end
            local show=ping.DisplayPing
            function ping.DisplayPing(data)
                record(data)
                show(data)
                protectMarkers()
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
        while (control && control->mParent!=view) control=control->mParent;
        return view && control;
    }
    bool Warning() const { return Active() && Owns(MAUI_InputCaptures().Current()); }
    bool Key(Window::Input event,const std::array<bool,256>& keys) {
        if (event.type!=WM_CHAR && event.type!=WM_KEYDOWN) return false;
        const int key=int(event.key);
        // UIUtil.MakeInputModal listens for KeyDown on the captured group.
        // Keep releases with the world to clear held modifiers.
        if (Warning()) {
            if (event.type==WM_KEYDOWN) {
                MauiKeyEvent sample{MET_KeyDown,KeycodeMSWToMaui(key),key,
                                    keys[VK_SHIFT],keys[VK_CONTROL],keys[VK_MENU]};
                frame->Input().HandleKey(sample);
            }
            return true;
        }
        auto* edit=dynamic_cast<CMauiEdit*>(MAUI_KeyboardFocus());
        if (!edit || !Owns(edit)) return false;
        int code=key;
        if (event.type==WM_KEYDOWN) {
            if (key==VK_SHIFT || key==VK_MENU || key==VK_CONTROL) return false;
            // Windows sends text, Return, Backspace and Escape via WM_CHAR.
            // Forward navigation keys here and swallow world shortcuts.
            if (key!=VK_LEFT && key!=VK_RIGHT && key!=VK_END && key!=VK_HOME &&
                key!=VK_UP && key!=VK_DOWN && key!=VK_PRIOR && key!=VK_NEXT &&
                key!=VK_DELETE && key!=VK_INSERT) return true;
            code=KeycodeMSWToMaui(key);
        }
        MauiKeyEvent sample{MET_Char,code,key,keys[VK_SHIFT],keys[VK_CONTROL],keys[VK_MENU]};
        frame->Input().HandleKey(sample);
        return true;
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
    bool Wheel(int x,int y,WPARAM buttons,bool alt) {
        if (!Hit(x,y) || MAUI_GetDragger()) return false;
        const auto state=LOWORD(buttons);
        MauiMouseEvent event{MauiMouseMessage::Wheel,x,y,bool(state&MK_LBUTTON),
            bool(state&MK_MBUTTON),bool(state&MK_RBUTTON),bool(state&MK_CONTROL),
            bool(state&MK_SHIFT),alt,short(HIWORD(buttons)),WHEEL_DELTA};
        frame->Input().HandleMouse(event,{});
        return !event.skipped;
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
        const bool over=enabled && (Warning() || Hit(x,y));
        const bool held=Captured();
        if (!over && !held) {
            if (Owns(MauiFrameInput::HoveredControl())) Cancel();
            return false;
        }
        const auto state=LOWORD(m.key);
        // Moving a named marker temporarily disables its hit test. The
        // dragger still receives actual screen positions through release.
        auto* from=static_cast<CMauiControl*>(origin.Get());
        const bool dragPoint=held && from && (from->IsHitTestDisabled() || dynamic_cast<CMauiEdit*>(from));
        MauiMouseEvent event{type,over||dragPoint?x:-1,over||dragPoint?y:-1,bool(state&MK_LBUTTON),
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
            if (s.frameServices.uiHidden || !Owns(control) || control->IsHidden()) Cancel();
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
