#pragma once
#include "stock_play_control.h"
#include "stock_play_files.h"
#include "stock_play_construction.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/GamePauseMenu.h"
#include "../src/moho/LocalOptionsView.h"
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
    ui::LocalOptionsView options;
    int optionsWheel=0;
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
    void Bind(stocksave::Session* slot=nullptr,CMauiFrame* mission=nullptr,FrontendOptions* retained=nullptr) {
        files.session=slot;
        if (slot) {
            ui::LocalOptionsView::Services services;
            services.lua=s.L;
            services.preferences=&s.profile.data;
            services.retained=retained;
            services.width=int(width);
            services.height=int(height);
            services.device=&controls.v.device;
            services.painter=&hud.Painter();
            services.context=[this]() -> const GameDisplayHost::Context& {
                return controls.host.renderer.GetContext();
            };
            options.Bind(hud.PauseHost(),std::move(services));
        }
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
        auto& pause=hud.PauseHost();
        pause.campaign=mission!=nullptr;
        if (slot && slot->Campaign()) pause.scenarioName=slot->Manager().mGame.mUnknown48;
        pause.pause=[this] {
            beforeMenu=controls.paused;
            optionsWheel=0;
            controls.CancelDrag();
            controls.Shift(false);
            s.input.mouse.space=false;
            controls.keys.fill(false);
            worldButtons=0;
            controls.paused=true;
        };
        pause.resume=[this] { controls.paused=beforeMenu; };
        pause.files=[this](bool load,bool campaign) {
            if (!files.session || campaign!=files.session->Campaign()) return;
            files.Open(load,hud.Painter(),controls.v.device,s,width,height);
            if (files.panel.Visible()) controls.paused=true;
        };
        pause.confirmedRestart=[this] { files.change={SessionChange::Kind::Restart,{}}; };
        pause.confirmedExit=[this] {
            if (controls.host.returnToMenu) files.change={SessionChange::Kind::Lobby,{}};
            else controls.host.quit=true;
        };
        controls.intercept=[this](Window::Input m) { return Input(m); };
    }
    ~PlayerUI() {
        controls.intercept={};
        if (installed) s.orders.allowEndMode=std::move(priorEnd);
    }

    const ui::Element* Find(const char* name) const {
        if (options.Visible()) return options.Find(name);
        if (files.panel.Visible()) return files.panel.Find(name);
        if (research->Open()) return research->Find(name);
        if (objectives && !hud.MenuVisible()) if (auto* item=objectives->Find(name)) return item;
        return hud.Find(name);
    }
    const ui::Element* At(int x,int y) const {
        if (options.Visible()) return options.Pick(x,y);
        if (files.panel.Visible()) return files.panel.Pick(x,y);
        if (research->Open()) return research->At(x,y);
        if (objectives && !Modal()) if (auto* item=objectives->At(x,y)) return item;
        return hud.At(x,y);
    }
    bool Warning() const { return hud.ConfirmingExit() && !hud.MenuVisible(); }
    bool Modal() const {
        return hud.ConfirmingExit() || hud.MenuVisible() || files.panel.Visible() ||
               options.Visible() || research->Open();
    }
    void ToggleResearch(bool fromHud) {
        if (worldButtons || panelButtons || options.Visible() || hud.MenuVisible() ||
            hud.ConfirmingExit() || s.sim.mStopped) return;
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
    void Draw(draw::UnitOverlay& overlay,draw::VisionPass& fog,float fraction,float elapsed,bool padCommands=false) {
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
        if (!hud.Draw(overlay.Primitives(),hover,pressed,surface,padCommands))
            throw std::runtime_error(hud.Error());
        if (objectives && !objectives->Draw(overlay.Primitives(),hover,pressed,elapsed,
                                             hud.MenuVisible(),research->Open()))
            throw std::runtime_error(objectives->Error());
        if (!research->Open() && !padCommands) {
            bool active=s.input.mouse.inside && !worldButtons && !panelButtons && !Modal();
            const auto& cursor=s.cursorState.current;
            auto* unit=active && !hover && cursor.valid ?
                       dynamic_cast<UserUnit*>(cursor.target.Get()):nullptr;
            if (!info.Draw(overlay.Primitives(),active?controls.x:-1,active?controls.y:-1,unit,elapsed))
                throw std::runtime_error(info.Error());
        }
        if (!research->Draw(overlay.Primitives(),hover,pressed))
            throw std::runtime_error(research->Error());
        if (!files.panel.Draw(overlay.Primitives(),{int(width),int(height),hover,pressed,{}},elapsed) ||
            !options.Draw(overlay.Primitives(),{int(width),int(height),hover,pressed,{}},elapsed))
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
        if (show!=hud.MenuVisible()) hud.ShowMenu(show);
    }
    template<class Panel>
    bool ModalPointer(Panel& panel,Window::Input m,int& wheelRemainder) {
        if (m.type==WM_CAPTURECHANGED || m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE) {
            panel.CancelPointer();
            if (m.type!=WM_CAPTURECHANGED) wheelRemainder=0;
            panelButtons=0;
            pressed=rightPressed=nullptr;
        } else if (m.type==WM_MOUSELEAVE) {
            panel.Pointer(MET_MouseExit,-1,-1);
            return false;
        } else {
            POINT p{short(LOWORD(m.point)),short(HIWORD(m.point))};
            if (m.type==WM_MOUSEWHEEL) ScreenToClient(controls.host.window,&p);
            EMauiEventType type=MET_MouseMotion;
            int button=0,wheel=0;
            switch (m.type) {
            case WM_MOUSEMOVE:break;
            case WM_MOUSEWHEEL:
                wheelRemainder+=short(HIWORD(m.key));
                wheel=wheelRemainder/WHEEL_DELTA;
                wheelRemainder%=WHEEL_DELTA;
                type=MET_WheelRotation;
                break;
            case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
                button=1;
                type=m.type==WM_LBUTTONDOWN?MET_ButtonPress:MET_ButtonDClick;
                panelButtons=MK_LBUTTON;
                break;
            case WM_LBUTTONUP:button=1;type=MET_ButtonRelease;panelButtons=0;break;
            default:return true;
            }
            controls.x=p.x;
            controls.y=p.y;
            if (!s.input.mouse.inside) controls.Pointer(MET_MouseEnter,0,LOWORD(m.key),0);
            if (type==MET_WheelRotation) {
                // High-resolution wheels may send a fraction of a detent.
                // The stock list and scrollbar inspect the sign per event.
                int step=wheel>0?1:-1;
                for (;wheel;wheel-=step) panel.Pointer(type,p.x,p.y,0,step);
            } else panel.Pointer(type,p.x,p.y,button);
        }
        return true;
    }
    bool OptionsInput(Window::Input m) {
        if (m.type==WM_KEYDOWN && !panelButtons) {
            if (m.key==VK_ESCAPE) {
                if (!(m.point&(1L<<30))) options.Escape();
            } else if (m.key==VK_UP || m.key==VK_DOWN || m.key==VK_PRIOR || m.key==VK_NEXT) {
                options.Character(KeycodeMSWToMaui(int(m.key)),controls.x,controls.y);
            }
            return true;
        }
        return ModalPointer(options,m,optionsWheel);
    }
    bool FileInput(Window::Input m) {
        auto& panel=files.panel;
        if (m.type==WM_CHAR) {
            if (m.key==8 || (m.key>=32 && m.key!=127)) panel.Character(int(m.key),files.modifiers);
        } else if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) {
            if (!panelButtons) files.Key(unsigned(m.key),m.type==WM_KEYDOWN,bool(m.point&(1L<<30)));
        } else {
            if (m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE) files.modifiers=0;
            if (!ModalPointer(panel,m,files.wheel)) return false;
        }
        files.Collect();
        if (panel.Visible() || files.change) return true;
        // The PC menu closes before opening a selector. The paused world
        // remains suspended until the user explicitly resumes it.
        panelButtons=0;
        controls.paused=beforeMenu;
        Menu(true);
        return true;
    }
    void Builder(const ui::Element& button) {
        hud.GoToBuilder(button,controls.v.controller);
    }
    void Action(const ui::Element& e,const ui::Action& a) {
        const auto& name=a.name;
        if (name=="HudOpenMenu") Menu(true);
        else if (name=="HudOpenResearch") ToggleResearch(true);
        else if (hud.MenuVisible()) hud.HandleMenu(e,a);
        else if (name=="MiniMapToggle") hud.ToggleMap();
        else if (name=="GotoBuilder") Builder(e);
        else if (s.sim.mStopped || s.view.selected.empty()) return;
        else hud.HandleCommand(e,a,s.orders);
    }
    void Click(const ui::Element& e,bool right,unsigned state) {
        if (!e.enabled || !e.visible) return;
        if (research->Open()) {
            if (!right && !s.sim.mStopped && !research->Click(e))
                throw std::runtime_error(research->Error());
            return;
        }
        if (hud.ConfirmingExit()) {
            auto action=e.events.find(7);
            if (!right && action!=e.events.end())
                for (auto& a:action->second) hud.HandleMenu(e,a);
            return;
        }
        if (objectives && !hud.MenuVisible() && objectives->Click(e,right)) return;
        if (hud.OnSelection(controls.x,controls.y)) {
            auto& groups=hud.Groups();
            auto a=groups.Hit(controls.x,controls.y);
            if (a.control==&e) hud.SelectGroup(a,right);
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
        int event=hud.MenuVisible()?22:5;
        auto found=e.events.find(event);
        if (found!=e.events.end()) for (auto& action:found->second) Action(e,action);
    }
    bool Input(Window::Input m) {
        if (files.change) return true;
        if (options.Visible()) return OptionsInput(m);
        if (files.panel.Visible()) return FileInput(m);
        if (m.type==WM_CHAR) return true;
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
