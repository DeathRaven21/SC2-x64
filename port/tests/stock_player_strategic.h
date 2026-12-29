#pragma once
#include "stock_player_ranges.h"
#include "../src/moho/DiskBdf.h"
#include "../src/moho/StrategicScene.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UISceneDraw.h"
#include "../src/moho/UIScenePath.h"
#include "../src/moho/VirtualFileSystem.h"

namespace stockplay {
struct PlayerStrategic {
    stockworld::Session& s;
    StrategicView& view;
    BasicBDFLoadInterface bdf;
    ui::SceneDisplay display;
    ui::SceneRuntime runtime{bdf,display};
    StrategicSceneHost host;
    StrategicScene scene{view,host};
    ui::ScenePainter* painter=nullptr;
    unsigned held=0;

    PlayerStrategic(stockworld::Session& source,StrategicView& strategic):s(source),view(strategic) {}
    void Bind(ID3DDeviceResources& device,ui::ScenePainter& canvas,
              std::function<float()> distance,std::function<draw::Point2()> pointer,
              std::function<void(const char*)> play={}) {
        painter=&canvas;
        runtime.host.width=int(width);
        runtime.host.height=int(height);
        runtime.host.device=&device;
        runtime.host.resolve=[](const char* name) {
            auto path=ui::ScenePath(name);
            return DISK_GetFileSystem()->Resolve(path.c_str());
        };
        runtime.builtins.play=[play=std::move(play)](const char* cue) {
            if (play) play(cue);
            return true;
        };
        runtime.builtins.execute=[](const char*) {};
        ui::SceneScriptHost scripts;
        scripts.state=s.L;
        runtime.Initialize(scripts);
        host.Attach(runtime);
        host.lua=s.L;
        host.camera=&s.camera;
        host.distance=std::move(distance);
        host.projection.pointer=std::move(pointer);
        Require(scene.Initialize(),"Strategic view scenes");
        for (auto* panel:display.scenes)
            if (!canvas.PrepareLayers(*panel,s.L)) throw std::runtime_error(canvas.Error());
    }
    bool Captured() const { return held!=0; }
    ui::Element* Hit(int x,int y) const {
        if (!scene.Shown() || s.frameServices.uiHidden || host.cursorBlocked) return nullptr;
        // Only dynamic count checkboxes handle input. Ignore all authored
        // background layers and the marker templates on the foreground.
        auto* item=scene.Foreground()->Pick(x,y,true);
        if (!item || item->kind!=ui::Kind::Checkbox || !item->enabled || !item->visible) return nullptr;
        auto* group=view.Find(unsigned(item->userData));
        return group && group->visible && scene.Widget(*group)==item?item:nullptr;
    }
    void Send(ui::Element* item,EMauiEventType type,int x,int y,unsigned state) {
        if (!item) return;
        MauiEvent event;
        event.type=type;
        event.keyCode=1;
        event.x=float(x);
        event.y=float(y);
        event.modifiers=((state&MK_SHIFT)?1u:0u)|((state&MK_CONTROL)?2u:0u)|
                        ((state&MK_LBUTTON)?8u:0u)|((state&MK_MBUTTON)?16u:0u)|
                        ((state&MK_RBUTTON)?32u:0u);
        runtime.ticks.Dispatch(*item,event);
    }
    void Hover(ui::Element* item,int x,int y,unsigned state) {
        auto& current=runtime.host.current;
        if (item==current) return;
        Send(current,MET_MouseExit,x,y,state);
        current=item;
        Send(current,MET_MouseEnter,x,y,state);
    }
    void Cancel(bool keepRelease=false) {
        if (auto* capture=runtime.host.capture) {
            capture->buttonPressed=false;
            host.projection.checkbox.SetState(*capture,0);
        }
        runtime.host.capture=nullptr;
        if (!keepRelease) held=0;
        Hover(nullptr,-1,-1,0);
    }
    void CaptureChanged() {
        // ReleaseCapture also sends this after an ordinary button up.
        // Keep its hover target until the pointer actually leaves the marker.
        if (Captured() || runtime.host.capture) Cancel();
    }
    void Advance(float elapsed,bool modal) {
        if (!painter) return;
        host.hidden=s.frameServices.uiHidden;
        host.cursorBlocked=modal;
        scene.Update();
        runtime.stack.Update(elapsed);
        auto* item=runtime.host.capture;
        if (!scene.Shown() || (item && !item->visible)) Cancel(!modal);
        else if (runtime.host.current && !runtime.host.current->visible) Hover(nullptr,-1,-1,0);
    }
    bool Pointer(Window::Input m,bool enabled) {
        if (m.type==WM_MOUSELEAVE) {
            Hover(nullptr,-1,-1,0);
            return false;
        }
        const bool left=m.type==WM_LBUTTONDOWN || m.type==WM_LBUTTONDBLCLK;
        const bool right=m.type==WM_RBUTTONDOWN || m.type==WM_RBUTTONDBLCLK;
        const bool up=m.type==WM_LBUTTONUP || m.type==WM_RBUTTONUP;
        if (!left && !right && !up && m.type!=WM_MOUSEMOVE) return false;
        int x=short(LOWORD(m.point)),y=short(HIWORD(m.point));
        auto* item=enabled?Hit(x,y):nullptr;
        const unsigned state=LOWORD(m.key);
        if (!item && !held) {
            Hover(nullptr,x,y,state);
            return false;
        }
        // StrategicMarkers clears these two host slots on removal. Keep
        // the button number separately to consume the matching release.
        auto& captured=runtime.host.capture;
        Hover(held && captured!=item?nullptr:item,x,y,state);
        if (!held && (left || right)) {
            held=left?MK_LBUTTON:MK_RBUTTON;
            captured=item;
            if (left) Send(item,MET_ButtonPress,x,y,state);
        } else if (up && held==unsigned(m.type==WM_LBUTTONUP?MK_LBUTTON:MK_RBUTTON)) {
            if (captured && held==MK_LBUTTON) {
                if (captured==item) Send(captured,MET_ButtonRelease,x,y,state);
                else {
                    captured->buttonPressed=false;
                    host.projection.checkbox.SetState(*captured,0);
                }
            }
            held=0;
            captured=nullptr;
        }
        return true;
    }
    void Draw(PrimBatcher& batch) {
        if (!painter || host.hidden || s.frameServices.uiHidden || !scene.Background() ||
            (!scene.Shown() && !scene.Background()->visible)) return;
        ui::ScenePainter::State state{int(width),int(height),runtime.host.current,runtime.host.capture,{}};
        // The stock display walks its entries in insertion order, including
        // the remaining background animation after the count panel hides.
        if (!painter->Draw(batch,display,0,state)) throw std::runtime_error(painter->Error());
    }
};
} // namespace stockplay
