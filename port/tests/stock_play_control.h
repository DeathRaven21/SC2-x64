#pragma once
#include "stock_play_window.h"
#include "stock_frame_view.h"
#include <functional>

namespace stockplay {
// These are temporary test shortcuts. Eligibility still comes from the
// player's build list and placement goes through the shipped command mode.
constexpr const char* shortcuts=R"lua(
local blueprints = {
    B='b0702', M='b0701', F='b0001', D='b0101', R='b0801',
    T='l0101', E='l0002',
}
function ChooseBlueprint(key)
    local selection=GetSelectedUnits()
    if not selection or not selection[1] then return end
    local _,_,builds=GetUnitCommandData(selection)
    if not builds then return end
    for _,id in ipairs(EntityCategoryGetUnitList(builds)) do
        -- The Cybran basic land unit is the Loyalist assault bot.
        local prefix=string.sub(id,1,2)
        local suffix=(key=='T' and prefix=='uc') and 'l0103' or blueprints[key]
        if (prefix=='uu' or prefix=='uc' or prefix=='ui') and id==prefix..suffix then
            if key=='T' or key=='E' then
                IssueBlueprintCommand('UNITCOMMAND_BuildFactory',id,1,false)
            else
                mode.StartCommandMode('build',{name=id})
            end
            return
        end
    end
end
)lua";

struct Controls {
    Window& host;
    stockworld::Session& s;
    stockframe::View& v;
    std::array<bool,256> keys{};
    bool middle=false,paused=false;
    int x=int(width)/2,y=int(height)/2;
    const char* choice=nullptr;
    std::function<bool(Window::Input)> intercept{};

    void BindKeys() {
        auto handle=reinterpret_cast<MauiKeyInput::Handle>(host.window);
        auto& input=s.keyboard;
        input.windows={{handle,handle}};
        input.foreground=handle;
        input.keyState=[this](int key) -> std::int16_t {
            return unsigned(key)<keys.size() && keys[key]?-32768:0;
        };
        input.Bind(s.L);
    }
    ~Controls() { s.keyboard.keyState={}; }

    void Home() {
        auto* commander=s.receiver.FindUnit({0});
        if (!commander) return;
        auto p=commander->mPosition;
        v.Focus(p.x,p.z,55);
    }
    // Intersect two viewport rays with the same plane to get pan speed,
    // including the current perspective, zoom and camera heading.
    void Pan(float dx,float dy) {
        if (!dx && !dy) return;
        auto& c=v.controller;
        auto point=[&](float px,float py) {
            auto ray=c.ScreenRay({width*.5f+px,height*.5f+py});
            if (!(ray.direction.y<-.01f)) return c.Focus();
            auto distance=(c.Focus().y-ray.origin.y)/ray.direction.y;
            return ray.origin+ray.direction*distance;
        };
        auto change=point(dx,dy)-point(0,0);
        c.goal.x+=change.x;
        c.goal.z+=change.z;
        c.ClampFocus();
    }
    void Scroll(float dt) {
        float rate=dt*height*.67f;
        Pan(rate*(int(keys[VK_RIGHT])-int(keys[VK_LEFT])),
            rate*(int(keys[VK_DOWN])-int(keys[VK_UP])));
    }
    void Shift(bool down) {
        keys[VK_SHIFT]=down;
    }
    void CancelDrag() {
        s.input.CancelSelection();
        s.input.CancelBuild();
        s.input.CancelEdit();
        s.input.context={};
        s.services.ResetFormation();
        middle=false;
    }
    void Stop() {
        CancelDrag();
        EndUserCommandMode(s.L);
        auto selected=s.orders.Selected();
        s.orders.Issue(selected,SUnitCommand(UNITCOMMAND_Stop),true,false);
    }
    void Key(WPARAM key,bool down) {
        if (key>=keys.size() || keys[key]==down) return;
        keys[key]=down;
        if (key==VK_SPACE) {
            s.input.mouse.space=down;
            if (!down) Pointer(MET_MouseMotion,0,0,0);
        }
        if (!down) return;
        if (key==VK_HOME) { Home(); return; }
        if (key==VK_OEM_PLUS || key==VK_ADD || key==VK_OEM_MINUS || key==VK_SUBTRACT) {
            auto& client=s.client.clients;
            int step=key==VK_OEM_PLUS || key==VK_ADD?1:-1;
            client.RequestGameSpeed(std::clamp(client.GameSpeed()+step,-10,10));
            return;
        }
        if (key==VK_PAUSE || key=='Q') { paused=!paused; return; }
        if (key==VK_ESCAPE) {
            if (s.input.SelectionDrag() || s.input.BuildDrag() || s.input.EditDrag() || middle)
                CancelDrag();
            else if (!GetUserCommandMode(s.L).name.empty()) EndUserCommandMode(s.L);
            else host.quit=true;
            return;
        }
        if (s.sim.mStopped || s.view.selected.empty()) return;
        if (key=='S') Stop();
        if (key=='P' || key=='A')
            s.world.StartControllerOrder(s.services,key=='P'?"RULEUCC_Patrol":"RULEUCC_Attack",false);
        const char* label=key=='B'?"Generator":key=='F'?"Land factory":key=='M'?"Extractor":
                          key=='D'?"Point defense":key=='R'?"Research":
                          key=='T'?"Land unit":key=='E'?"Engineer":nullptr;
        if (label) {
            if (!GetUserCommandMode(s.L).name.empty()) EndUserCommandMode(s.L);
            lua_getglobal(s.L,"ChooseBlueprint");
            char k=char(key);
            lua_pushlstring(s.L,&k,1);
            if (lua_pcall(s.L,1,0,0)) {
                const char* error=lua_tostring(s.L,-1);
                throw std::runtime_error(error?error:"Production hotkey");
            }
            choice=label;
        }
    }
    void Pointer(EMauiEventType type,int key,unsigned state,int wheel) {
        auto& e=s.event;
        e.type=type;
        e.keyCode=key;
        e.x=float(x);e.y=float(y);
        e.modifiers=((state&MK_SHIFT)?1u:0u)|((state&MK_CONTROL)?2u:0u)|
                    ((state&MK_LBUTTON)?8u:0u)|((state&MK_MBUTTON)?16u:0u)|((state&MK_RBUTTON)?32u:0u);
        e.wheelRotation=wheel;
        e.wheelDelta=wheel?WHEEL_DELTA:0;
        Shift(bool(e.modifiers&1));
        keys[VK_CONTROL]=bool(e.modifiers&2);
        s.input.Handle(e,s.cursorState);
    }
    void Handle(Window::Input m) {
        if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) { Key(m.key,m.type==WM_KEYDOWN); return; }
        if (m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE || m.type==WM_CAPTURECHANGED) {
            CancelDrag();
            if (m.type!=WM_CAPTURECHANGED) {
                keys.fill(false);
                s.input.mouse.space=false;
                Pointer(MET_MouseExit,0,0,0);
            }
            return;
        }
        if (m.type==WM_MOUSELEAVE) { Pointer(MET_MouseExit,0,0,0);return; }
        POINT pt{short(LOWORD(m.point)),short(HIWORD(m.point))};
        if (m.type==WM_MOUSEWHEEL) ScreenToClient(host.window,&pt);
        auto dx=pt.x-x,dy=pt.y-y;
        x=pt.x;y=pt.y;
        unsigned state=LOWORD(m.key);
        if (m.type==WM_MBUTTONDOWN || m.type==WM_MBUTTONDBLCLK) { middle=true;return; }
        if (m.type==WM_MBUTTONUP) { middle=false;return; }
        if (middle && m.type==WM_MOUSEMOVE) { Pan(float(-dx),float(-dy));return; }
        if (!s.input.mouse.inside) Pointer(MET_MouseEnter,0,state,0);
        switch (m.type) {
        case WM_MOUSEMOVE:
            s.input.mouse.deltaX=dx;s.input.mouse.deltaY=dy;
            Pointer(MET_MouseMotion,0,state,0); break;
        case WM_MOUSEWHEEL: Pointer(MET_WheelRotation,0,state,short(HIWORD(m.key))); break;
        case WM_LBUTTONDOWN: Pointer(MET_ButtonPress,1,state,0); break;
        case WM_LBUTTONDBLCLK: Pointer(MET_ButtonDClick,1,state,0); break;
        case WM_LBUTTONUP: Pointer(MET_ButtonRelease,1,state,0); break;
        case WM_RBUTTONDOWN: Pointer(MET_ButtonPress,3,state,0); break;
        case WM_RBUTTONDBLCLK: Pointer(MET_ButtonDClick,3,state,0); break;
        case WM_RBUTTONUP: Pointer(MET_ButtonRelease,3,state,0); break;
        }
    }
    void Poll() {
        host.Poll();
        if (IsWindowVisible(host.window))
            s.keyboard.foreground=reinterpret_cast<MauiKeyInput::Handle>(GetForegroundWindow());
        std::vector<Window::Input> pending;
        pending.swap(host.events);
        for (auto m:pending) {
            if (host.quit) break;
            if (!intercept || !intercept(m)) Handle(m);
        }
    }
};
} // namespace stockplay
