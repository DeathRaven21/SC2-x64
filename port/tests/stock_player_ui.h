#pragma once
#include "stock_play_control.h"
#include "stock_play_files.h"
#include "stock_play_construction.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/HudFireLua.h"
#include "../src/moho/HudAbilityCommand.h"
#include "../src/moho/WorldViewFocus.h"
#include "../src/moho/HoverView.h"
#include "../src/moho/ConstructionOrders.h"
#include "../src/moho/ResearchView.h"
#include "../src/moho/ObjectiveView.h"
#include "../src/moho/MiniMap.h"
#include "../src/moho/UnitEnums.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/VisionPass.h"

namespace stockplay {
// The host supplies time, local pause, rendering and messages to the PC
// scenes. Operators still submit through the stock player command stream.
struct PlayerUI {
    Controls& controls;
    stockworld::Session& s;
    WorldViewFocus worldFocus;
    std::function<bool(bool)> priorEnd;
    bool installed=false;
    ui::GameHud hud;
    ui::HudAbilityCommand abilityKey{Console::Get(),&s.orders};
    ui::HudFireBinding fire{s.groups,[this] { hud.CycleFire(s.orders); }};
    PlayerConstruction production{controls,hud};
    LocalFiles files;
    ui::HoverView info{s.L,s.orders,s.receiver,hud};
    draw::MiniMap map;
    std::unique_ptr<ui::ResearchView> research;
    std::unique_ptr<ui::ObjectiveView> objectives;
    bool beforeMenu=false;
    unsigned worldButtons=0,panelButtons=0;
    const ui::Element* pressed=nullptr;
    const ui::Element* rightPressed=nullptr;

    explicit PlayerUI(Controls& c) : controls(c),s(c.s),hud(c.v.device) {
        Require(map.Load(c.v.device,c.v.base),"Minimap");
    }
    void Bind(stocksave::Session* slot=nullptr,CMauiFrame* mission=nullptr) {
        files.session=slot;
        hud.SetOrderInstaller([this] {
            if (installed) return;
            priorEnd=std::move(s.orders.allowEndMode);
            installed=true;
            s.orders.allowEndMode=[this](bool request) {
                return worldFocus.AllowEndMode(s.L,request,false);
            };
        });
        if (!hud.Load(s.L,width,height,slot!=nullptr)) throw std::runtime_error(hud.Error());
        if (!info.Load(width,height)) throw std::runtime_error(info.Error());
        research=std::make_unique<ui::ResearchView>(s.L,s.orders,hud.Painter());
        if (!research->Load(width,height)) throw std::runtime_error(research->Error());
        production.Bind(mission,[this] { info.TooltipScene().visible=false; });
        hud.Find("b_research")->enabled=true;
        if (mission) {
            objectives=std::make_unique<ui::ObjectiveView>(s.L,s.objectives,hud.Painter());
            if (!objectives->Load(width,height,&controls.v.controller,research.get()))
                throw std::runtime_error(objectives->Error());
        }
        controls.intercept=[this](Window::Input m) { return Input(m); };
    }
    ~PlayerUI() {
        controls.intercept={};
        if (installed) s.orders.allowEndMode=std::move(priorEnd);
    }

    const ui::Element* Find(const char* name) const {
        if (files.panel.Visible()) return files.panel.Find(name);
        if (research->Open()) return research->Find(name);
        if (objectives && !hud.MenuVisible()) if (auto* item=objectives->Find(name)) return item;
        return hud.Find(name);
    }
    const ui::Element* At(int x,int y) const {
        if (files.panel.Visible()) return files.panel.Pick(x,y);
        if (research->Open()) return research->At(x,y);
        if (objectives && !hud.MenuVisible()) if (auto* item=objectives->At(x,y)) return item;
        return hud.At(x,y);
    }
    bool Modal() const { return hud.MenuVisible() || research->Open(); }
    void ToggleResearch(bool fromHud) {
        if (worldButtons || panelButtons || hud.MenuVisible() || s.sim.mStopped) return;
        controls.keys.fill(false);
        controls.Shift(false);
        s.input.mouse.space=false;
        if (hud.ShowingFireOptions()) hud.ToggleFireOptions();
        if (!research->Toggle(fromHud)) throw std::runtime_error(research->Error());
    }
    const ui::Element* Hover() const {
        if (worldButtons || !s.input.mouse.inside) return nullptr;
        return At(controls.x,controls.y);
    }
    bool Over() const { return panelButtons || Modal() || Hover(); }
    void Draw(draw::UnitOverlay& overlay,draw::VisionPass& fog,float fraction,float elapsed) {
        if (!hud.Update(s.orders,s.receiver,controls.paused,fraction,elapsed,&s.services))
            throw std::runtime_error(hud.Error());
        production.Sync();
        auto surface=[&](const ui::Element& e) {
            return e.name!="map_image" ||
                map.Draw(overlay,s.receiver,s.orders,*s.sim.mMap,s.camera,fog,hud.MapRect(),fraction,
                         controls.v.controller.Focus().y);
        };
        auto* hover=Hover();
        auto& groups=hud.Groups();
        groups.Hover(hover && !Modal() && hud.SelectionVisible() ?
                     groups.Hit(controls.x,controls.y) : ui::SelectionBar::Action{});
        if (!hud.Draw(overlay.Primitives(),hover,pressed,surface))
            throw std::runtime_error(hud.Error());
        if (objectives && !objectives->Draw(overlay.Primitives(),hover,pressed,elapsed,
                                             hud.MenuVisible(),research->Open()))
            throw std::runtime_error(objectives->Error());
        if (!research->Open()) {
            bool active=s.input.mouse.inside && !worldButtons && !panelButtons && !Modal();
            const auto& cursor=s.cursorState.current;
            auto* unit=active && !hover && cursor.valid ?
                       dynamic_cast<UserUnit*>(cursor.target.Get()):nullptr;
            if (!info.Draw(overlay.Primitives(),active?controls.x:-1,active?controls.y:-1,unit,elapsed))
                throw std::runtime_error(info.Error());
        }
        if (!research->Draw(overlay.Primitives(),hover,pressed))
            throw std::runtime_error(research->Error());
        if (!files.panel.Draw(overlay.Primitives(),hud.Painter(),{width,height,hover,pressed,{}}))
            throw std::runtime_error(hud.Painter().Error());
    }
    void GoToMap(int x,int y) {
        auto& terrain=*s.sim.mMap;
        auto p=draw::MiniMap::WorldAt(terrain,hud.MapRect(),{float(x),float(y)});
        auto& camera=controls.v.controller;
        camera.FocusPosition({p.x,terrain.SurfaceHeight(p.x,p.y),p.y},0);
        camera.ClampFocus();
        controls.v.SyncCamera();
    }
    void Menu(bool show) {
        if (show==hud.MenuVisible()) return;
        if (show) {
            beforeMenu=controls.paused;
            controls.CancelDrag();
            controls.Shift(false);
            s.input.mouse.space=false;
            controls.keys.fill(false);
            worldButtons=0;
        }
        controls.paused=show || beforeMenu;
        hud.ShowMenu(show);
    }
    void Builder(const ui::Element& button) {
        const auto& ids=hud.BuildersFor(button);
        if (ids.empty()) return;
        // Cycle over each idle set, skipping buildings lost since the last frame.
        std::size_t first=0;
        for (std::size_t i=0;i<ids.size();++i)
            if (s.driver.mSelection.Contains(ids[i])) { first=i+1;break; }
        for (std::size_t n=0;n<ids.size();++n) {
            auto* unit=s.receiver.FindUnit({ids[(n+first)%ids.size()]});
            if (!unit) continue;
            UserSelection selected;
            selected.try_emplace(unit,unit);
            s.orders.Select(selected,true);
            controls.v.controller.FocusPosition(unit->mPosition,.2f);
            return;
        }
    }
    void Action(const ui::Element& e,const ui::Action& a) {
        const auto& name=a.name;
        if (name=="HudOpenMenu") Menu(true);
        else if (name=="HudOpenResearch") ToggleResearch(true);
        else if (name=="RequestResumeGame") Menu(false);
        else if (name=="RequestSaveGame" || name=="RequestLoadGame") {
            auto mode=name=="RequestSaveGame"?LocalFiles::Mode::Save:LocalFiles::Mode::Load;
            files.Open(mode,hud.Painter(),s,width,height);
        }
        else if (name=="RequestEndGame" || name=="RequestRestart") {
            files.restarting=name=="RequestRestart";
            hud.Find("t_dialog")->style.text=files.restarting?
                (objectives?"Restart this mission and lose unsaved progress?":
                 "Restart this skirmish and lose unsaved progress?"):
                objectives?"End this mission without saving?":"End this skirmish without saving?";
            hud.ConfirmExit(true);
        }
        else if (name=="DialogButton1Press" && hud.ConfirmingExit()) {
            if (files.restarting) files.change={SessionChange::Kind::Restart,{}};
            else if (controls.host.returnToMenu) files.change={SessionChange::Kind::Lobby,{}};
            else controls.host.quit=true;
        }
        else if (name=="DialogButton2Press") hud.ConfirmExit(false);
        else if (name=="MiniMapToggle") hud.ToggleMap();
        else if (name=="GotoBuilder") Builder(e);
        else if (s.sim.mStopped || s.view.selected.empty()) return;
        else hud.HandleCommand(e,a,s.orders);
    }
    void Click(const ui::Element& e,bool right,unsigned state) {
        if (!e.enabled || !e.visible) return;
        if (files.panel.Visible()) {
            if (!right) files.Accept(files.panel.Click(e,files.twice),s);
            return;
        }
        if (research->Open()) {
            if (!right && !s.sim.mStopped && !research->Click(e))
                throw std::runtime_error(research->Error());
            return;
        }
        if (objectives && !hud.MenuVisible() && objectives->Click(e,right)) return;
        if (hud.OnSelection(controls.x,controls.y)) {
            auto& groups=hud.Groups();
            auto a=groups.Hit(controls.x,controls.y);
            if (a.control==&e) groups.Activate(s.orders,a,right);
            return;
        }
        if (hud.OnProduction(controls.x,controls.y) && !s.sim.mStopped) {
            auto& bar=hud.Production();
            auto a=bar.Hit(controls.x,controls.y);
            if (a.control!=&e) return;
            if (a.kind==ui::ConstructionBar::Kind::SelectCargo) {
                // Mark the same passenger set the world order handler will
                // read, even when several events land before the next beat.
                if (bar.ActivateCargo(s.orders,a,s.receiver,s.services) &&
                    !hud.Update(s.orders,s.receiver,controls.paused,s.cursorState.fraction,0,&s.services))
                    throw std::runtime_error(hud.Error());
                return;
            }
            ui::construction::Activate(bar,a,s.orders,
                       {right,bool(state&MK_SHIFT),bool(state&MK_CONTROL)},production.input.feedback);
            return;
        }
        if (right) return;
        // PC scene definitions use different click bindings for the HUD,
        // the main menu and the two-button in-game dialog.
        int event=hud.ConfirmingExit()?7:hud.MenuVisible()?22:5;
        auto found=e.events.find(event);
        if (found!=e.events.end()) for (auto& action:found->second) Action(e,action);
    }
    bool Input(Window::Input m) {
        if (files.change) return true;
        if (m.type==WM_CHAR) {
            if (files.panel.Visible()) files.panel.Character(unsigned(m.key));
            return true;
        }
        if (files.panel.Visible()) {
            if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) {
                if (m.type==WM_KEYDOWN && !panelButtons)
                    files.Accept(files.panel.Key(unsigned(m.key)),s);
                return true;
            }
            if (m.type==WM_MOUSEWHEEL) {
                if (!panelButtons) files.panel.Scroll(-short(HIWORD(m.key))/WHEEL_DELTA);
                return true;
            }
            if (m.type==WM_LBUTTONDOWN || m.type==WM_LBUTTONDBLCLK)
                files.twice=m.type==WM_LBUTTONDBLCLK;
        }
        if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) {
            if (!Modal() && production.Key(m)) return true;
            if (m.key==VK_TAB) {
                if (m.type==WM_KEYDOWN && !(m.point&(1L<<30))) ToggleResearch(false);
                return true;
            }
            if (m.type==WM_KEYDOWN && m.key==VK_ESCAPE) {
                if (m.point&(1L<<30)) return true;
                if (panelButtons) { pressed=rightPressed=nullptr;return true; }
                if (research->Open()) research->Close();
                else if (hud.ConfirmingExit()) hud.ConfirmExit(false);
                else if (hud.MenuVisible()) Menu(false);
                else if (hud.ShowingFireOptions()) hud.ToggleFireOptions();
                else if (worldButtons) { controls.CancelDrag();return true; }
                else if (GetUserCommandMode(s.L).name.empty()) Menu(true);
                else return false;
                return true;
            }
            return Modal();
        }
        if (m.type==WM_CANCELMODE || m.type==WM_CAPTURECHANGED || m.type==WM_KILLFOCUS) {
            if (m.type!=WM_CAPTURECHANGED) production.Release();
            pressed=rightPressed=nullptr;
            panelButtons=worldButtons=0;
            return false;
        }
        if (m.type==WM_MOUSELEAVE) return false;
        POINT p{short(LOWORD(m.point)),short(HIWORD(m.point))};
        if (m.type==WM_MOUSEWHEEL) ScreenToClient(controls.host.window,&p);
        unsigned down=0,up=0;
        switch (m.type) {
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: down=MK_LBUTTON;break;
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: down=MK_RBUTTON;break;
        case WM_MBUTTONDOWN: case WM_MBUTTONDBLCLK: down=MK_MBUTTON;break;
        case WM_LBUTTONUP: up=MK_LBUTTON;break;
        case WM_RBUTTONUP: up=MK_RBUTTON;break;
        case WM_MBUTTONUP: up=MK_MBUTTON;break;
        }
        if (down) production.Release();
        auto* e=At(p.x,p.y);
        if (down && hud.ShowingFireOptions() &&
            (!e || (e->name!="orders_firemode" && e->name.compare(0,9,"firemode_")!=0)))
            hud.ToggleFireOptions();
        // Keep ownership from press to release, even across the panel boundary.
        if (worldButtons || (!panelButtons && !e && !Modal())) {
            worldButtons=(worldButtons|down)&~up;
            return false;
        }
        controls.x=p.x;
        controls.y=p.y;
        if (!s.input.mouse.inside) controls.Pointer(MET_MouseEnter,0,LOWORD(m.key),0);
        panelButtons=(panelButtons|down)&~up;
        if (m.type==WM_MOUSEWHEEL && !Modal() && hud.OnSelection(p.x,p.y)) {
            hud.Groups().Scroll(-short(HIWORD(m.key))/WHEEL_DELTA);
            return true;
        }
        if (m.type==WM_MOUSEWHEEL && !Modal() && hud.OnProduction(p.x,p.y)) {
            hud.Production().Scroll(-short(HIWORD(m.key))/WHEEL_DELTA);
            return true;
        }
        if (down==MK_LBUTTON) pressed=e;
        if (down==MK_RBUTTON) rightPressed=e;
        if (pressed && pressed->name=="map_image" &&
            (down==MK_LBUTTON || m.type==WM_MOUSEMOVE || up==MK_LBUTTON))
            GoToMap(p.x,p.y);
        if (up==MK_LBUTTON || up==MK_RBUTTON) {
            bool right=up==MK_RBUTTON;
            auto& held=right?rightPressed:pressed;
            auto* origin=held;
            held=nullptr;
            if (origin && origin==e) Click(*origin,right,LOWORD(m.key));
        }
        return true;
    }
};
} // namespace stockplay
