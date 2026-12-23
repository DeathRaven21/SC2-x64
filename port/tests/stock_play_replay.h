#pragma once
#include "stock_replay_controls.h"
#include "stock_player_ui.h"

namespace stockplay {
// Match playback owns the clock. The world still receives the published
// frames, camera and selection state but never an army command source.
struct ReplayPlayer {
    stockreplay::Controller watch;
    PlayerUI& panels;
    Controls& controls;

    ReplayPlayer(stockworld::Session& s,stockreplay::Playback& playback,PlayerUI& view)
        :watch(s,playback),panels(view),controls(view.controls) {}
    void Bind() {
        auto& painter=panels.hud.Painter();
        if (!watch.hud.Initialize(painter,controls.s.L,width,height))
            throw std::runtime_error("Replay controls "+painter.Error());
        watch.Refresh();
        panels.hud.PauseHost().replay=true;
        panels.hud.Find("b_research")->enabled=false;
        auto next=std::move(controls.intercept);
        controls.intercept=[this,next](Window::Input event) {
            return Input(event) || (next && next(event));
        };
    }
    bool Over() const {
        return watch.Pressed() || (controls.s.input.mouse.inside &&
               watch.hud.Hit(controls.x,controls.y));
    }
    bool Input(Window::Input event) {
        using Action=ui::ReplayAction;
        switch (event.type) {
        case WM_CAPTURECHANGED: case WM_CANCELMODE: case WM_KILLFOCUS:
            watch.CancelPointer();
            return false;
        case WM_MOUSELEAVE:
            if (watch.Pressed()) watch.CancelPointer();
            return false;
        }
        if (panels.Modal()) {
            watch.CancelPointer();
            return false;
        }
        if (event.type==WM_KEYDOWN || event.type==WM_KEYUP) {
            Action action=Action::None;
            switch (event.key) {
            case VK_PAUSE: action=Action::Pause; break;
            case VK_ADD: case VK_OEM_PLUS: action=Action::SpeedUp; break;
            case VK_SUBTRACT: case VK_OEM_MINUS: action=Action::SpeedDown; break;
            case VK_MULTIPLY: action=Action::NormalSpeed; break;
            case VK_TAB: return true;
            default: return false;
            }
            if (event.type==WM_KEYDOWN && !(event.point&(1L<<30))) watch.Apply(action);
            return true;
        }
        if (panels.worldButtons || panels.panelButtons || controls.middle) return false;
        POINT p{short(LOWORD(event.point)),short(HIWORD(event.point))};
        if (event.type==WM_MOUSEWHEEL) ScreenToClient(controls.host.window,&p);
        const bool held=watch.Pressed()!=nullptr;
        const bool hit=watch.hud.Hit(p.x,p.y);
        if (!held && !hit) return false;
        controls.PanelPointer(event);
        bool down=event.type==WM_LBUTTONDOWN || event.type==WM_LBUTTONDBLCLK;
        if (down || event.type==WM_LBUTTONUP) {
            watch.Button(down,p.x,p.y);
            if (watch.ReturnToTitle())
                panels.files.change={SessionChange::Kind::Lobby,{}};
        }
        return true;
    }
    void Draw(PrimBatcher& batch) {
        if (panels.Modal()) return;
        auto& painter=panels.hud.Painter();
        auto* over=Over()?watch.hud.Pick(controls.x,controls.y):nullptr;
        if (!watch.hud.Draw(batch,painter,{int(width),int(height),over,watch.Pressed(),{}}))
            throw std::runtime_error("Replay HUD "+painter.Error());
    }
};
} // namespace stockplay
