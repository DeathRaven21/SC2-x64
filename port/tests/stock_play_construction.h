#pragma once
#include "stock_play_cinematic.h"
#include "../src/moho/ConstructionInput.h"
#include "../src/moho/ConstructionLua.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/UIFocusLua.h"

namespace stockplay {
// The PC tray belongs to GameHud. Its keyboard and Lua paths share the
// visible controls, builders, predicted queues and local order stream.
struct PlayerConstruction {
    Controls& controls;
    stockworld::Session& s;
    ui::GameHud& hud;
    UIFocusBindings focus{s.groups,s.orders};
    ui::ConstructionBindings scripts{s.groups,&s.construction};
    ui::ConstructionHost host;
    ui::ConstructionController panel{host};
    ui::ConstructionInput input{panel,s.orders};
    PlayerLayers layers;
    CMauiFrame* frame=nullptr;
    bool dirty=false;

    PlayerConstruction(Controls& c,ui::GameHud& h):controls(c),s(c.s),hud(h) {}
    void Bind(CMauiFrame* campaign,std::function<void()> hideTip) {
        frame=campaign?campaign:layers.frame.get();
        Require(frame!=nullptr,"Build mode keyboard frame");
        host.lua=s.L;
        panel.scene=&hud.ProductionScene();
        input.services=&s.services;
        input.camera=&controls.v.controller;
        input.radial.updates.world=&s.receiver.Scene();
        input.feedback.scene=panel.scene;
        input.feedback.device=&controls.v.device;
        input.feedback.sound=s.services.sound;
        input.feedback.hideTip=std::move(hideTip);
        // Lua can notify while frames are being published. Do not read a
        // partial queue or reenter Update from a scene callback.
        input.radial.updates.queue=[this] { dirty=true; };
        input.presentation.strip=[this](UserUnit*) { dirty=true; };
        input.presentation.hotkeys=[this] { dirty=true; };
        s.construction={&input,&hud.Production()};
    }
    ~PlayerConstruction() {
        s.construction={};
        if (auto* focus=Focused()) focus->AbandonKeyboardFocus();
    }
    CMauiControl* Focused() const {
        auto* target=MAUI_KeyboardFocus();
        return frame && target && target->mRootFrame==frame?target:nullptr;
    }
    void Sync() {
        dirty=false;
        const bool shown=hud.ProductionVisible();
        if (!shown && panel.active && Focused()) panel.ResetBuildMode();
        panel.active=shown;
        if (shown) {
            panel.RefreshBuilders(s.orders);
            const auto n=std::to_string(hud.Production().SelectedTab());
            if (auto* tab=panel.scene->Find(("rb_tab_"+n).c_str()))
                panel.tab=ui::ConstructionTab(tab->userData);
        } else panel.builders.clear();
        frame->Collect();
    }
    void Refresh() {
        if (!dirty) return;
        if (!hud.Update(s.orders,s.receiver,controls.paused,s.cursorState.fraction,0,&s.services))
            throw std::runtime_error(hud.Error());
        Sync();
    }
    bool Key(const Window::Input& m) {
        Refresh();
        if (!Focused() || m.key>=controls.keys.size()) return false;
        const bool down=m.type==WM_KEYDOWN;
        if (down && (m.point&(1L<<30)) && (m.key=='B' || m.key==VK_ESCAPE)) return true;
        auto& keys=controls.keys;
        keys[m.key]=down;
        // The MSW converter covers special keys. Build mode compares the
        // uppercase letter and number row on KeyDown, before WM_CHAR.
        int code=KeycodeMSWToMaui(int(m.key));
        if (!code && ((m.key>='A' && m.key<='Z') || (m.key>='0' && m.key<='9')))
            code=int(m.key);
        MauiKeyEvent key{down?MET_KeyDown:MET_KeyUp,code,int(m.key),
                         keys[VK_SHIFT],keys[VK_CONTROL],keys[VK_MENU]};
        frame->Input().HandleKey(key);
        frame->Collect();
        return !key.skipped;
    }
    void Release() {
        if (auto* target=Focused()) {
            target->AbandonKeyboardFocus();
            frame->Collect();
        }
    }
};
} // namespace stockplay
