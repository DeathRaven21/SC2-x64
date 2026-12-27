#pragma once
#include "stock_play_control.h"
#include "stock_play_pause.h"
#include "stock_play_tracking.h"
#include "stock_play_files.h"
#include "stock_play_audio.h"
#include "stock_modal_keys.h"
#include "stock_play_construction.h"
#include "stock_unit_text.h"
#include "stock_maui_layers.h"
#include "stock_ping.h"
#include "stock_player_ranges.h"
#include "stock_player_rally.h"
#include "stock_player_strategic.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/GamePauseMenu.h"
#include "../src/moho/LocalOptionsView.h"
#include "../src/moho/LocalScoreView.h"
#include "../src/moho/WorldViewGestures.h"
#include "../src/moho/HudFireLua.h"
#include "../src/moho/HudAbilityCommand.h"
#include "../src/moho/WorldViewFocus.h"
#include "../src/moho/HoverView.h"
#include "../src/moho/HudTipInput.h"
#include "../src/moho/ConstructionOrders.h"
#include "../src/moho/ResearchView.h"
#include "../src/moho/ObjectiveView.h"
#include "../src/moho/TransmissionView.h"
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
    PlayerTracking tracking;
    ui::GamePauseBinding menuKey{s.groups,&hud.PauseMenu()};
    ModalKeys modalKeys;
    WorldViewPanel worldPanel;
    ui::LocalScoreView scores;
    int chatWheel=0;
    unsigned chatModifiers=0;
    ui::HudAbilityCommand abilityKey{Console::Get(),&s.orders};
    ui::HudFireBinding fire{s.groups,[this] { hud.CycleFire(s.orders); }};
    PlayerConstruction production{controls,hud};
    PlayerUnitText unitText{s};
    PlayerPings pings{s};
    PlayerRanges ranges{s};
    std::optional<PlayerRally> rally;
    PlayerStrategic strategic{s,ranges.strategic};
    LocalFiles files;
    ui::LocalOptionsView options;
    int optionsWheel=0;
    ui::HoverView info{s.L,s.orders,s.receiver,hud};
    std::unique_ptr<ui::HudTipInput> tips;
    const bool* displayTips=nullptr;
    draw::MiniMap map;
    std::unique_ptr<ui::ResearchView> research;
    std::unique_ptr<CConFunc> researchKey;
    std::unique_ptr<ui::ObjectiveView> objectives;
    PlayerPause pauseClock{s,controls.paused};
    unsigned worldButtons=0,panelButtons=0;
    const ui::Element* pressed=nullptr;
    const ui::Element* rightPressed=nullptr;
    std::string soundHover;

    explicit PlayerUI(Controls& c) : controls(c),s(c.s),hud(c.v.device) {
        Require(map.Load(c.v.device,c.v.base),"Minimap");
    }
    void Bind(stocksave::Session* slot=nullptr,CMauiFrame* mission=nullptr,FrontendOptions* retained=nullptr,
              ui::SceneRuntime* scenes=nullptr,const bool* tooltips=nullptr) {
        files.session=slot;
        if (slot || s.launch.replay) {
            ui::LocalOptionsView::Services services;
            services.lua=s.L;
            services.preferences=&s.profile.data;
            services.retained=retained;
            services.width=int(width);
            services.height=int(height);
            services.device=&controls.v.device;
            services.painter=&hud.Painter();
            services.maxAnisotropy=controls.host.MaxAnisotropy();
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
        if (!hud.Load(s.L,width,height,slot!=nullptr,&s.profile.data)) throw std::runtime_error(hud.Error());
        if (auto* marker=hud.Find("tracking_bg"); marker && !s.launch.replay)
            tracking.Bind(controls.v.controller,s.L,*marker);
        if (!info.Load(width,height)) throw std::runtime_error(info.Error());
        tips=std::make_unique<ui::HudTipInput>(s.L,scenes,info.Tooltip(),int(width),int(height));
        displayTips=tooltips;
        research=std::make_unique<ui::ResearchView>(s.L,s.orders,hud.Painter());
        research->SetSound([](const std::string& cue) { PlayerAudio::Play(cue.c_str()); });
        if (!research->Load(width,height)) throw std::runtime_error(research->Error());
        // The PC command (0xc02de0) and the HUD open the same window.
        if (!s.launch.replay && !Console::Get().Find("ToggleResearchMenu"))
            researchKey=std::make_unique<CConFunc>(Console::Get(),"ToggleResearchMenu",
                "Toggles the display of the research menu.",[this](const ConsoleArgs&) {
                    if (!files.change && !files.panel.Visible() && !scores.ChatActive())
                        ToggleResearch(false);
                });
        production.Bind(mission,[this] { info.TooltipScene().visible=false; });
        unitText.Bind(*production.frame,mission!=nullptr);
        pings.Bind(unitText);
        ranges.Bind();
        if (!mission && !s.launch.replay) rally.emplace(s).Bind();
        if (!s.launch.replay) strategic.Bind(controls.v.device,hud.Painter(),
            [this] { return controls.v.controller.Distance(); },
            [this] { return draw::Point2{float(controls.x),float(controls.y)}; },
            PlayerAudio::Play);
        hud.Find("b_research")->enabled=true;
        if (mission) {
            objectives=std::make_unique<ui::ObjectiveView>(s.L,s.objectives,hud.Painter());
            if (!objectives->Load(width,height,&controls.v.controller,research.get()))
                throw std::runtime_error(objectives->Error());
        }
        auto& pause=hud.PauseHost();
        pause.campaign=mission!=nullptr;
        if (slot && !mission && !slot->Campaign() && !s.launch.replay) {
            ui::LocalScoreView::Services services;
            services.lua=s.L;
            services.armies=&s.receiver.Player();
            services.focusArmy=[this] { return int(s.receiver.FocusArmy()); };
            services.manager=slot->SkirmishManager();
            services.launch=&slot->Original();
            services.uiHidden=&s.frameServices.uiHidden;
            services.width=int(width);
            services.height=int(height);
            services.device=&controls.v.device;
            services.painter=&hud.Painter();
            services.play=PlayerAudio::Play;
            services.hideWorld=[this](bool hidden) {
                WorldViewGestures gestures{s.input};
                if (hidden) gestures.Hide(worldPanel);
                else gestures.Show(worldPanel);
            };
            Require(scores.Bind(pause,std::move(services)),"PC skirmish scoreboard");
        }
        if (slot && slot->Campaign()) pause.scenarioName=slot->Operation();
        pauseClock.Bind(hud,[this] {
            optionsWheel=0;
            controls.CancelDrag();
            controls.Shift(false);
            s.input.mouse.space=false;
            controls.keys.fill(false);
            worldButtons=0;
        },[this] { return files.panel.Visible() || options.Visible(); });
        pause.files=[this](bool load,bool campaign) {
            if (!files.session || campaign!=files.session->Campaign()) return;
            files.Open(load,hud.Painter(),controls.v.device,s,width,height);
            if (files.panel.Visible()) pauseClock.Enter();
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
        if (hud.MenuVisible() || hud.ConfirmingExit()) return hud.Find(name);
        if (research->Open()) if (auto* item=research->Find(name)) return item;
        if (auto* item=scores.Find(name)) return item;
        if (objectives && !hud.MenuVisible()) if (auto* item=objectives->Find(name)) return item;
        return hud.Find(name);
    }
    const ui::Element* At(int x,int y) const {
        if (options.Visible()) return options.Pick(x,y);
        if (files.panel.Visible()) return files.panel.Pick(x,y);
        if (hud.MenuVisible() || hud.ConfirmingExit()) return hud.At(x,y);
        if (research->Open()) if (auto* item=research->At(x,y)) return item;
        if (auto* item=scores.Pick(x,y)) return item;
        if (objectives && !Modal()) if (auto* item=objectives->At(x,y)) return item;
        return hud.At(x,y);
    }
    bool Warning() const { return hud.ConfirmingExit() && !hud.MenuVisible(); }
    bool Modal() const {
        return hud.ConfirmingExit() || hud.MenuVisible() || files.panel.Visible() ||
               options.Visible() || scores.ChatActive();
    }
    void ToggleResearch(bool fromHud) {
        if (worldButtons || panelButtons || options.Visible() || hud.MenuVisible() ||
            hud.ConfirmingExit() || s.sim.mStopped) return;
        soundHover.clear();
        if (hud.ShowingFireOptions()) hud.ToggleFireOptions();
        if (!research->Toggle(fromHud)) throw std::runtime_error(research->Error());
    }
    const ui::Element* Hover() const {
        if (worldButtons || !s.input.mouse.inside) return nullptr;
        return At(controls.x,controls.y);
    }
    bool Over() const {
        return panelButtons || Modal() || Hover() || pings.Captured() || strategic.Captured() ||
               (!worldButtons && s.input.mouse.inside &&
                (pings.Hit(controls.x,controls.y) || strategic.Hit(controls.x,controls.y)));
    }
    void UpdateObjectives(float elapsed) {
        if (objectives) objectives->Advance(elapsed,hud.MenuVisible(),research->Open());
    }
    void Advance(float elapsed) {
        if (Modal()) pings.Cancel();
        pings.Advance(unitText,elapsed);
        strategic.Advance(elapsed,Modal());
        // HudController advances the objective clock on each UI update,
        // including updates where there is no new back buffer.
        UpdateObjectives(elapsed);
    }
    void UpdateHud(float fraction,float elapsed) {
        if (!hud.Update(s.orders,s.receiver,controls.paused,fraction,elapsed,&s.services))
            throw std::runtime_error(hud.Error());
        production.Sync();
        scores.Update(elapsed);
    }
    void Draw(draw::UnitOverlay& overlay,draw::VisionPass& fog,float fraction,float elapsed,
              bool padCommands,bool visible,bool cinematic,ui::TransmissionView* transmission=nullptr) {
        if (visible) UpdateHud(fraction,elapsed);
        const bool world=visible && !s.frameServices.uiHidden;
        // Replay announcements use the frame's ordinary text pass.
        MauiLayers::Draw(*production.frame,overlay.Primitives(),width,height,
                         cinematic || (world && s.launch.replay),world,unitText,pings);
        auto drawTransmission=[&] {
            if (transmission && !transmission->Draw(overlay.Primitives()))
                throw std::runtime_error(transmission->Error());
        };
        // A cinematic can leave the speaker visible while hiding the HUD.
        if (!visible) { drawTransmission();return; }
        strategic.Draw(overlay.Primitives());
        auto surface=[&](const ui::Element& e) {
            return e.name!="map_image" ||
                map.Draw(overlay,s.receiver,s.orders,*s.sim.mMap,s.camera,fog,hud.MapRect(),fraction,
                         controls.v.controller.Focus().y);
        };
        auto* hover=Hover();
        // Other panels can use the same control names. Only accept a hit
        // from the in-game HUD before forwarding mouse enter and exit.
        auto* owner=hover && !padCommands && !Modal() && !s.frameServices.uiHidden?
                    hud.Find(hover->name.c_str()):nullptr;
        tips->Update(owner==hover?owner:nullptr,!displayTips || *displayTips,elapsed);
        auto& groups=hud.Groups();
        groups.Hover(hover && !Modal() && hud.SelectionVisible() ?
                     groups.Hit(controls.x,controls.y) : ui::SelectionBar::Action{});
        auto& batch=overlay.Primitives();
        const ui::ScenePainter::State state{int(width),int(height),hover,pressed,surface};
        if (!hud.DrawMain(batch,state,padCommands))
            throw std::runtime_error(hud.Error());
        if (!research->Open() && !padCommands) {
            bool active=s.input.mouse.inside && !worldButtons && !panelButtons && !Modal();
            const auto& cursor=s.cursorState.current;
            auto* unit=active && !hover && !strategic.Hit(controls.x,controls.y) && cursor.valid ?
                       dynamic_cast<UserUnit*>(cursor.target.Get()):nullptr;
            if (!info.Draw(overlay.Primitives(),active?controls.x:-1,active?controls.y:-1,unit,elapsed))
                throw std::runtime_error(info.Error());
        }
        if (!scores.Draw(overlay.Primitives(),{int(width),int(height),hover,pressed,{}}))
            throw std::runtime_error(hud.Painter().Error());
        if (!research->Draw(batch,hover,pressed))
            throw std::runtime_error(research->Error());
        // The PC registers hud_pip before objectives and the pause and file scenes.
        drawTransmission();
        if (objectives) {
            // The PC loads objective_status after research_tip. The research
            // screen hides the objective list, but its notice stays visible.
            if (!objectives->Paint(batch,hover,pressed))
                throw std::runtime_error(objectives->Error());
        }
        if (!hud.DrawModal(batch,state)) throw std::runtime_error(hud.Error());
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
    bool ChatInput(Window::Input m) {
        if (m.type==WM_CHAR) {
            if (m.key==8 || m.key==9 || m.key==13 || (m.key>=32 && m.key!=127))
                scores.Character(int(m.key),chatModifiers);
        } else if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) {
            bool down=m.type==WM_KEYDOWN;
            unsigned bit=m.key==VK_SHIFT?1u:m.key==VK_CONTROL?2u:0u;
            if (down) chatModifiers|=bit;
            else chatModifiers&=~bit;
            if (down && m.key==VK_ESCAPE) {
                scores.CloseChat();
                panelButtons=0;
            } else if (down && (m.key==VK_LEFT || m.key==VK_RIGHT || m.key==VK_HOME ||
                                m.key==VK_END || m.key==VK_DELETE || m.key==VK_INSERT))
                scores.Character(KeycodeMSWToMaui(int(m.key)),chatModifiers);
        } else {
            if (m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE) chatModifiers=0;
            if (!ModalPointer(scores,m,chatWheel)) return false;
        }
        if (!scores.ChatActive()) {
            chatWheel=0;
            chatModifiers=0;
        }
        return true;
    }
    bool OptionsInput(Window::Input m) {
        // A shortcut can open the layout between a press and its release.
        // Let PlayerControls clear that key even if the action was rebound.
        if (m.type==WM_KEYUP && m.key<controls.keys.size() && controls.keys[m.key]) return false;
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
            // Ctrl and Shift may change while dragging inside the name field.
            if (!panelButtons || m.key==VK_SHIFT || m.key==VK_CONTROL)
                files.Key(unsigned(m.key),m.type==WM_KEYDOWN,bool(m.point&(1L<<30)));
        } else {
            if (m.type==WM_KILLFOCUS || m.type==WM_CANCELMODE) files.modifiers=0;
            if (!ModalPointer(panel,m,files.wheel)) return false;
        }
        files.Collect();
        if (panel.Visible() || files.change) return true;
        // The PC skirmish returns directly to the world after saving
        // or backing out. Release just the selector's own pause request.
        panelButtons=0;
        pauseClock.Leave();
        if (files.session && files.session->Campaign()) Menu(true);
        return true;
    }
    void Builder(const ui::Element& button) {
        hud.GoToBuilder(button,controls.v.controller);
    }
    // These panels use direct input instead of SceneRuntime. Replay only
    // the sound actions attached to this exact control and event. A radio
    // button can have both a press and a selection cue on the PC.
    static void SoundEvent(const ui::Element& e,int event) {
        auto it=e.events.find(event);
        if (it!=e.events.end())
            for (auto& a:it->second) if (a.name=="PlaySound") PlayerAudio::Play(a.argument.c_str());
    }
    void SoundEnter(const ui::Element* item) {
        if (!item || !item->enabled || !item->visible) { soundHover.clear();return; }
        // The grid can be rebuilt between messages. Never retain its controls.
        if (soundHover==item->name) return;
        soundHover=item->name;
        SoundEvent(*item,MET_MouseEnter);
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
        if (research->Open() && !hud.MenuVisible() && !hud.ConfirmingExit() &&
            research->At(controls.x,controls.y)==&e) {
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
        if (scores.Visible() && scores.Pick(controls.x,controls.y)==&e) {
            if (!right) for (auto type:{MET_ButtonPress,MET_ButtonRelease})
                scores.Pointer(type,controls.x,controls.y,1);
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
            using Kind=ui::ConstructionBar::Kind;
            if (a.kind==Kind::PauseConstruction || a.kind==Kind::RepeatQueue) {
                // PC queue buttons update their checks before issuing orders.
                // L can read the new state before the next HUD refresh.
                if (right || !s.driver.mSelection.Contains(bar.BuilderId())) return;
                production.panel.RefreshBuilders(s.orders);
                if (a.kind==Kind::PauseConstruction) production.panel.TogglePause(s.orders);
                else production.panel.ToggleRepeat(s.orders);
                return;
            }
            if (a.kind==Kind::SelectCargo) {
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
        modalKeys.Track(m.type,m.key);
        const bool cancelled=m.type==WM_CANCELMODE || m.type==WM_CAPTURECHANGED || m.type==WM_KILLFOCUS;
        if (cancelled) {
            if (m.type!=WM_CAPTURECHANGED) { production.Release();soundHover.clear(); }
            pressed=rightPressed=nullptr;
            panelButtons=worldButtons=0;
        }
        if (cancelled || Modal()) {
            pings.Cancel();
            strategic.Cancel();
        }
        if (files.change) return true;
        if (options.Visible() || files.panel.Visible() || scores.ChatActive()) soundHover.clear();
        if (options.Visible()) return OptionsInput(m);
        if (files.panel.Visible()) return FileInput(m);
        if (scores.ChatActive()) return ChatInput(m);
        if (!Modal() && pings.Key(m,controls.keys)) return true;
        if (m.type==WM_CHAR) return true;
        if (m.type==WM_KEYDOWN || m.type==WM_KEYUP) {
            if (m.type==WM_KEYDOWN && hud.MenuVisible() && !hud.ConfirmingExit() &&
                !s.sim.mStopped && !panelButtons &&
                modalKeys.Handle(m.key,m.point,"UI_Lua UIToggleMainMenu()")) return true;
            if (!Modal() && production.Key(m)) return true;
            if (m.type==WM_KEYDOWN && m.key==VK_ESCAPE) {
                // Only an unclaimed world key goes to uimain.EscapeHandler.
                const bool fallback=!controls.UsesEscapeBinding();
                if (!fallback && !panelButtons && !worldButtons &&
                    !Modal() && !hud.ShowingFireOptions()) return false;
                if (m.point&(1L<<30)) return true;
                if (panelButtons) { pressed=rightPressed=nullptr;return true; }
                if (hud.ConfirmingExit()) hud.ConfirmExit(false);
                else if (hud.MenuVisible()) Menu(false);
                else if (hud.ShowingFireOptions()) hud.ToggleFireOptions();
                else if (worldButtons) { controls.CancelDrag();return true; }
                else if (fallback && GetUserCommandMode(s.L).name.empty()) Menu(true);
                else return false;
                return true;
            }
            return Modal();
        }
        if (cancelled) return false;
        if (m.type==WM_MOUSELEAVE) {
            soundHover.clear();
            strategic.Pointer(m,false);
            return pings.Pointer(m,false);
        }
        if (!worldButtons && !panelButtons && !Modal() && pings.Warning() &&
            (m.type==WM_MOUSEWHEEL || pings.Pointer(m,true))) {
            controls.PanelPointer(m);
            return true;
        }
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
        // The score and file scenes dispatch their own Maui events.
        bool direct=e && !worldButtons && (!scores.Visible() || scores.Pick(p.x,p.y)!=e);
        SoundEnter(direct?e:nullptr);
        if (direct && e->enabled && down==MK_LBUTTON) SoundEvent(*e,MET_ButtonPress);
        if (down && hud.ShowingFireOptions() &&
            (!e || (e->name!="orders_firemode" && e->name.compare(0,9,"firemode_")!=0)))
            hud.ToggleFireOptions();
        if (!worldButtons && !panelButtons && !pings.Captured() &&
            strategic.Pointer(m,!e && !Modal() && !pings.Hit(p.x,p.y))) {
            pings.Pointer(m,false);
            controls.PanelPointer(m);
            return true;
        }
        if (!worldButtons && !panelButtons && pings.Pointer(m,!e && !Modal())) {
            controls.PanelPointer(m);
            return true;
        }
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
            if (origin && origin==e) {
                if (direct && e->enabled && !right) {
                    SoundEvent(*e,MET_ButtonRelease);
                    if (e->kind==ui::Kind::Button || e->kind==ui::Kind::Toggle) SoundEvent(*e,22);
                    if (e->kind==ui::Kind::Toggle) SoundEvent(*e,21);
                }
                Click(*origin,right,LOWORD(m.key));
            }
        }
        return true;
    }
};
} // namespace stockplay
