#pragma once
#include "stock_replay_controls.h"
#include "stock_replay_keys.h"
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
        switch (event.type) {
        case WM_CAPTURECHANGED: case WM_CANCELMODE: case WM_KILLFOCUS:
            watch.CancelPointer();
            return false;
        case WM_MOUSELEAVE:
            if (watch.Pressed()) watch.CancelPointer();
            return false;
        }
        // The replay strip is drawn above F10, F1 and Options. It still
        // handles its buttons while the open panel owns keyboard input.
        if (panels.Modal() && (event.type<WM_MOUSEFIRST || event.type>WM_MOUSELAST))
            return false;
        // Modifiers may have been released before the original key.
        // Always let the controls clear their held state on key-up.
        if (event.type==WM_KEYUP) return false;
        if (event.type==WM_KEYDOWN) {
            const auto& key=controls.keys;
            return stockreplay::BlocksObserverAction(event.key,key[VK_SHIFT],key[VK_CONTROL],key[VK_MENU]);
        }
        // A world arrow retains its capture through release over the replay bar.
        if (panels.worldButtons || panels.panelButtons || controls.middle || panels.pings.Captured())
            return false;
        POINT p{short(LOWORD(event.point)),short(HIWORD(event.point))};
        if (event.type==WM_MOUSEWHEEL) ScreenToClient(controls.host.window,&p);
        const bool held=watch.Pressed()!=nullptr;
        const bool hit=watch.hud.Hit(p.x,p.y);
        if (!held && !hit) return false;
        const bool moved=!controls.s.input.mouse.inside || controls.x!=p.x || controls.y!=p.y;
        controls.PanelPointer(event);
        // The finished replay still dispatches rollovers on its disabled
        // speed buttons. A press cue belongs only to an enabled button.
        auto* over=watch.hud.Hover(p.x,p.y);
        // Maui picks the current button on every pointer event. A play/pause
        // swap changes that target even if the next press is at the same pixel.
        if (moved || !event.afterRelease) panels.SoundEnter(over,p.x,p.y);
        bool down=event.type==WM_LBUTTONDOWN || event.type==WM_LBUTTONDBLCLK;
        if (over && over->enabled && (down || event.type==WM_RBUTTONDOWN ||
                                      event.type==WM_RBUTTONDBLCLK))
            panels.SoundEvent(*over,MET_ButtonPress);
        if (down || event.type==WM_LBUTTONUP) {
            watch.Button(down,p.x,p.y);
            if (watch.ReturnToTitle())
                panels.files.change={SessionChange::Kind::Lobby,{}};
        }
        return true;
    }
    void Draw(PrimBatcher& batch) {
        auto& painter=panels.hud.Painter();
        auto* over=Over()?watch.hud.Pick(controls.x,controls.y):nullptr;
        if (over && over->name!=panels.soundHover) over=nullptr;
        if (!watch.hud.Draw(batch,painter,{int(width),int(height),over,watch.Pressed(),{}}))
            throw std::runtime_error("Replay HUD "+painter.Error());
    }
};
} // namespace stockplay
