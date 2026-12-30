#pragma once
#include "stock_skirmish_camera.h"
#include "stock_play_control.h"
#include "../src/moho/SceneRender.h"

namespace stockplay {
// The PC exposes these actions via keymapper. Neither has a default key.
// Keep the name of the primary camera stable for global orders and zoom.
class SplitView {
    Controls& controls;
    Moho::CameraImpl* right=nullptr;
    std::shared_ptr<gpg::gal::RenderTarget> copy;
    bool otherPivot=false;
    std::function<bool()> blocked;
    inline static char token=0;

    static int Switch(lua_State* L) {
        lua_pushlightuserdata(L,&token);
        lua_rawget(L,LUA_REGISTRYINDEX);
        auto* self=static_cast<SplitView*>(lua_touserdata(L,-1));
        lua_pop(L,1);
        bool enabled=lua_toboolean(L,1)!=0,forced=lua_toboolean(L,2)!=0;
        if (!self || (!forced && self->blocked())) return 0;
        try {
            self->Set(enabled);
            return 0;
        } catch (const std::exception& error) {
            lua_pushstring(L,error.what());
        }
        return lua_error(L);
    }
    static unsigned LeftWidth() { return width/2-3; }
    static unsigned RightStart() { return width/2+3; }
    void Pick(int x) {
        auto& s=controls.s;
        auto* next=right && unsigned(std::max(x,0))>=RightStart()?right:nullptr;
        if (next==controls.pointerCamera) return;
        std::swap(otherPivot,s.input.mouse.rotated);
        controls.pointerCamera=next;
        s.input.camera=&controls.MouseCamera();
        controls.v.SyncCamera(controls.MouseCamera());
    }
    // Switching views happens after the map has applied its zoom settings.
    // The PC frames each view at unit aspect using the live maximum.
    static void Reframe(Moho::CameraImpl& camera,const Moho::STIMap& map,
                        unsigned left,unsigned columns) {
        camera.SetExpanded(true);
        camera.singlePrecisionZoom=true;
        camera.SetViewport({0,0},{1,1});
        camera.ResetWorld(map);
        camera.ClampFocus();
        camera.SetViewport({float(left),0},{float(columns),float(height)});
        camera.Advance(map,1.f,0.f);
        camera.RefreshView();
    }
    void Set(bool enabled) {
        using namespace Moho;
        auto& s=controls.s;
        auto& primary=controls.v.controller;
        auto& list=CameraList::Get();
        auto& map=*s.sim.mMap;
        if (enabled && !right) {
            right=&list.Create("WorldCamera2",map,s.L,[this] {
                auto& r=controls.s.receiver;
                return GameTimeSource::Frame{r.tick,r.fraction};
            });
            right->capture=primary.capture;
            right->tracking.bounds=primary.tracking.bounds;
            right->tracking.pose=primary.tracking.pose;
            right->tracking.setCursor=primary.tracking.setCursor;
            right->settings=primary.settings;
        }
        controls.CancelDrag();
        s.orders.Select({},true);
        Pick(0);
        if (right && !enabled) {
            list.Remove(*right);
            right=nullptr;
            copy.reset();
        }
        s.input.mouse.rotated=otherPivot=false;
        Reframe(primary,map,0,enabled?LeftWidth():width);
        if (right) Reframe(*right,map,RightStart(),width-RightStart());
        Pick(controls.x);
        controls.v.SyncCamera(controls.MouseCamera());
        auto borders=LuaImport(s.L,"/lua/ui/game/borders.lua");
        if (borders.Push()) {
            lua_pushboolean(s.L,enabled);
            lua_setfield(s.L,-2,"mapSplitState");
            lua_pop(s.L,1);
        }
    }
public:
    explicit SplitView(Controls& c) : controls(c) {}
    void Bind(std::function<bool()> lock) {
        auto* L=controls.s.L;
        blocked=std::move(lock);
        auto borders=Moho::LuaImport(L,"/lua/ui/game/borders.lua");
        stockskirmish::Require(borders.Push() && lua_istable(L,-1),"World view module");
        lua_pushcfunction(L,Switch);
        lua_setfield(L,-2,"SplitMapGroup");
        lua_pushboolean(L,0);
        lua_setfield(L,-2,"mapSplitState");
        lua_pop(L,1);
        lua_pushlightuserdata(L,&token);
        lua_pushlightuserdata(L,this);
        lua_rawset(L,LUA_REGISTRYINDEX);
        controls.routeCamera=[this](int x) {
            if (!right) return true;
            if (controls.middle || controls.s.input.mouse.captured || controls.s.input.SelectionDrag() ||
                controls.s.input.BuildDrag() || controls.s.input.EditDrag()) return true;
            Pick(x);
            return x<int(LeftWidth()) || x>=int(RightStart());
        };
    }
    ~SplitView() {
        if (!blocked) return;
        controls.routeCamera={};
        auto* L=controls.s.L;
        lua_pushlightuserdata(L,&token);
        lua_pushnil(L);
        lua_rawset(L,LUA_REGISTRYINDEX);
        if (right) {
            controls.pointerCamera=nullptr;
            controls.s.input.camera=&controls.v.controller;
            Moho::CameraList::Get().Remove(*right);
        }
    }
    void Resize() {
        if (!right) return;
        auto& main=controls.v.controller;
        main.SetViewport({0,0},{float(LeftWidth()),float(height)});
        right->SetViewport({float(RightStart()),0},{float(width-RightStart()),float(height)});
        main.RefreshView();
        right->RefreshView();
    }
    void Update(float fraction,float seconds,Moho::SharedRandom& visual,bool cinematic) {
        if (!right) return;
        auto& map=*controls.s.sim.mMap;
        right->playable=map.PlayableArea();
        right->Advance(map,fraction,seconds);
        right->RefreshView(cinematic,&visual);
    }
    void CaptureCameras() const {
        auto& s=controls.s;
        if (right) s.driver.SetCameras({controls.v.controller.View(),right->View()});
        else s.driver.SetCameras({s.camera});
    }
    Moho::CameraImpl& Display() const {
        return right && !Moho::draw::SceneRenderSettings::hideSecondary?*right:controls.v.controller;
    }
    struct Drawing {
        SplitView& state;
        explicit Drawing(SplitView& owner) : state(owner) {
            if (state.right) state.controls.v.SyncCamera(state.Display());
        }
        ~Drawing() {
            if (state.right) state.controls.v.SyncCamera(state.controls.MouseCamera());
        }
    };
    void Release() { copy.reset(); }
    void Compose() {
        if (!right) return;
        // SceneWorld clears the entire head per view. The last view supplies
        // the full-size scene underneath its viewport. This overlap is also
        // present in PC Dump_Frame captures, despite distinct input cameras.
        auto& device=controls.host.renderer;
        auto& color=controls.v.target.Color();
        if (!copy) copy=device.CreateRenderTarget({width,height,color->GetContext().format});
        stockskirmish::Require(bool(copy),"Split view resolve target");
        RECT region=&Display()==right?RECT{LONG(RightStart()),0,LONG(width),LONG(height)}:
                                       RECT{0,0,LONG(LeftWidth()),LONG(height)};
        device.Stretch(color,copy,nullptr,nullptr,false);
        device.Stretch(copy,color,nullptr,&region,false);
    }
};
} // namespace stockplay
