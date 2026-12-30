#pragma once
#include "../src/moho/UserOptions.h"
#include "stock_play_control.h"
#include "stock_play_pad.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/MauiFrameInput.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/HudGamepad.h"
#include "../src/moho/HudCommandAction.h"
#include "../src/moho/HudCommandScene.h"
#include "../src/moho/MauiJoystickLua.h"
#include "../src/moho/JoyEventMapper.h"
#include <array>
#include <functional>
#include <memory>
#include <new>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace stockplay {
namespace controller_detail {
// Native Lua callbacks borrow a Joystick*. Scripts may cache those callbacks
// beyond the lifetime of the player. Retain the inactive source in the user
// VM, with an empty device and no timer, handler or hardware after teardown.
struct Source final : gpg::ial::Device {
    gpg::ial::DeviceContext empty;
    // The player polls a session device. CMauiFrame installs its mapper
    // only on the global joystick. Keep this mapper with its own device,
    // including when the user VM retains a callback after leaving play.
    Moho::CJoyEventMapper mapper;
    Moho::Joystick joystick{this};
    explicit Source(lua_State* L) : mapper(L) { joystick.SetMapper(&mapper); }
    gpg::ial::DeviceContext& GetContext() override { return empty; }
    std::uint32_t Status() const override { return 0; }
    std::uint32_t Poll() override { return 0; }
    void Refresh() override {}

    using Owner=std::shared_ptr<Source>;
    static void Retain(lua_State* L,const Owner& source) {
        lua_pushlightuserdata(L,source.get());
        new(lua_newuserdata(L,sizeof(Owner))) Owner(source);
        lua_createtable(L,0,1);
        lua_pushcfunction(L,[](lua_State* state) {
            static_cast<Owner*>(lua_touserdata(state,1))->~Owner();
            return 0;
        });
        lua_setfield(L,-2,"__gc");
        lua_setmetatable(L,-2);
        lua_rawset(L,LUA_REGISTRYINDEX);
    }
};

// Preserve the PC script environment, including any original trigger stub.
struct Bindings {
    static constexpr const char* names[]={
        "IsJoystickButtonDown","IsJoystickButtonReleased","IsJoystickTriggerDown",
        "IsJoystickTriggerReleased","DisableVibrations","EnableVibrations",
        "KillVibrations","SetPrimaryJoystick","ReleasePrimaryJoystick"
    };
    std::array<Moho::LuaObject,std::size(names)> saved;
    lua_State* vm=nullptr;
    bool retained=false;

    void Install(lua_State* L,const Source::Owner& source) {
        if (vm) return;
        if (!retained) {
            Source::Retain(L,source);
            retained=true;
        }
        for (unsigned i=0;i<saved.size();++i) {
            lua_pushstring(L,names[i]);
            lua_rawget(L,LUA_GLOBALSINDEX);
            saved[i]=Moho::LuaObject(L,-1);
            lua_pop(L,1);
        }
        vm=L;
        source->joystick.Bind(L);
        Moho::MAUI_RegisterJoystickMethods(L,&source->joystick);
    }
    void Restore() {
        if (!vm) return;
        for (unsigned i=0;i<saved.size();++i) {
            lua_pushstring(vm,names[i]);
            if (!saved[i].Push()) lua_pushnil(vm);
            lua_rawset(vm,LUA_GLOBALSINDEX);
            saved[i].Release();
        }
        vm=nullptr;
    }
    ~Bindings() { Restore(); }
};
} // namespace controller_detail

// Construct after the controls and PC HUD. The caller observes Windows input
// before normal dispatch, advances timers before camera motion and samples
// the world after the updated camera has been synchronized.
template<class Control>
class PlayerController {
    using Joystick=Moho::Joystick;
    using Event=Moho::JoystickEvent;
    using Device=gpg::ial::Device;
    using Source=controller_detail::Source;

    Control& controls;
    stockworld::Session& s;
    Moho::ui::GameHud* hud=nullptr;
    Device* injected=nullptr;
    std::unique_ptr<gpg::ial::DeviceXI> hardware;
    Source::Owner source;
    controller_detail::Bindings bindings;
    std::unique_ptr<PadTimers> timers;
    std::unique_ptr<Moho::ui::HudGamepad> panel;
    bool interactive=false,active=false,suspended=false,needNeutral=true;
    bool frameBlocked=false,mouseInside=false,sampled=false;

    int answer=-1;
    bool Warning() const { return hud && hud->ConfirmingExit() && !hud->MenuVisible(); }
    bool Blocked() const {
        return frameBlocked || controls.worldSuspended || (blocked && blocked());
    }
    bool Available() const {
        if (!hud || (!interactive && !injected) || Blocked() || !s.keyboard.IsForeground()) return false;
        // While a controller layer owns focus it must receive the release
        // that returns focus to the world. Otherwise a blocked world cannot
        // safely accept a button using last frame's cursor.
        if (active && !Warning() && !Focused() && !controls.WorldHover(false,false)) return false;
        if (injected) return true;
        auto hwnd=controls.host.window;
        return hwnd && IsWindowVisible(hwnd) && !IsIconic(hwnd) && GetForegroundWindow()==hwnd;
    }
    void Start(std::uint64_t now) {
        if (!injected) {
            using Context=gpg::ial::DeviceContext;
            hardware=std::make_unique<gpg::ial::DeviceXI>(Context(Context::XInput));
        }
        source=std::make_shared<Source>(s.L);
        auto& stick=source->joystick;
        stick.UseDevice(injected?injected:hardware.get());
        stick.SetHandler([this](Event& e){ Deliver(e); },this);
        timers=std::make_unique<PadTimers>(stick,s.input,controls.axes,now);
    }
    void Load() {
        if (panel) return;
        panel=std::make_unique<Moho::ui::HudGamepad>(s.orders,s.input,hud->Painter());
        if (!panel->Load(width,height)) throw std::runtime_error("Controller HUD "+panel->Error());
        panel->Actions().dialog=[this](const Moho::DialogRequest& request) {
            if (dialog) dialog(request);
        };
        panel->Actions().localize=[this](const char* table,const char* key) {
            return localize?localize(table,key):std::string(key?key:"");
        };
    }
    void TakeControl() {
        Load();
        bindings.Install(s.L,source);
        if (Moho::GetUserOption(s.L,"joystick_vibration")) source->joystick.EnableVibrations();
        else source->joystick.DisableVibrations();
        mouseInside=s.input.mouse.inside;
        active=s.services.controller=controls.v.controller.controller=true;
        panel->Suspend(false);
        if (modeChanged) modeChanged(true);
    }
    void Release(bool pause) {
        suspended=pause;
        answer=-1;
        needNeutral=true;
        if (timers) timers->CancelWorld();
        if (!active) return;
        panel->Suspend(true);
        auto& stick=source->joystick;
        stick.OnTimer(Joystick::DoubleClickTimer);
        stick.KillVibrations();
        if (auto* pad=stick.GetController()) pad->UpdateVibration();
        stick.ReleasePrimary();
        bindings.Restore();
        active=s.services.controller=controls.v.controller.controller=false;
        controls.v.controller.SetStickStrength(1.f);
        s.input.mouse.inside=mouseInside;
        if (modeChanged) modeChanged(false);
    }
    static bool Intent(const Event& e) {
        if (e.type==Joystick::Press || e.type==Joystick::DoubleClick) return true;
        if (e.type==Joystick::Stick) {
            auto axis=e.stick==0?e.state.left:e.state.right;
            return axis.x || axis.y;
        }
        if (e.type==Joystick::Trigger)
            return (e.trigger==0?e.state.leftTrigger:e.state.rightTrigger).value>50;
        return false;
    }
    static bool Neutral(const Joystick::Controller& pad) {
        const auto& p=pad.GetControllerState();
        return p.connected && !pad.IsAnyButtonDown() && !p.left.x && !p.left.y && !p.right.x && !p.right.y &&
               p.leftTrigger.value<=50 && p.rightTrigger.value<=50;
    }
    void SampleWorld() {
        if (sampled || !Active() || Focused() || Warning() || !controls.WorldHover(false,Blocked())) return;
        controls.SampleCursor(true);
        sampled=true;
    }
    void Deliver(const Event& e) {
        if (e.type==Joystick::Disconnect) { Release(false);return; }
        if (suspended || needNeutral || !Available()) return;
        if (Warning()) {
            // Only a new press and its matching release may answer a warning.
            // In particular, the action that opened it cannot also accept it.
            Moho::MauiEvent event{};
            if (!Moho::MAUI_MakeJoystickEvent(event,e)) return;
            int choice=event.button==Moho::EMJB_A?0:event.button==Moho::EMJB_B?1:-1;
            if (choice<0) return;
            if (e.type==Joystick::Press || e.type==Joystick::DoubleClick) answer=choice;
            if (e.type==Joystick::Release && choice==answer) {
                hud->PauseDialog().Press(unsigned(choice));
                Release(false);
            }
            return;
        }
        if (!active) {
            if (!Intent(e)) return;
            // Leave an in-progress mouse gesture with its original device.
            if (controls.middle || s.input.mouse.captured || s.input.SelectionDrag() ||
                s.input.BuildDrag() || s.input.EditDrag() || !s.cursorState.padFocus ||
                controls.axes.cursorBlocked) {
                needNeutral=true;
                return;
            }
            TakeControl();
        }
        if (Blocked()) { Release(true);return; }
        SampleWorld();
        bool focused=Focused();
        panel->Handle(source->joystick,e,s.cursorState,&s.widget);
        if (Warning() || (!focused && Focused())) timers->CancelWorld();
        if (Blocked()) Release(true);
    }

public:
    std::function<void(bool)> modeChanged;
    std::function<void(const Moho::DialogRequest&)> dialog;
    std::function<std::string(const char*,const char*)> localize;
    std::function<bool()> blocked;

    explicit PlayerController(Control& c):controls(c),s(c.s) {}
    PlayerController(const PlayerController&)=delete;
    PlayerController& operator=(const PlayerController&)=delete;
    ~PlayerController() {
        if (!source) return;
        source->joystick.ClearHandler(this);
        modeChanged={};
        if (active) Release(true);
        timers.reset();
        source->joystick.UseDevice(source.get());
    }
    // A supplied test device must outlive the binding. A hidden window
    // without one never constructs an XInput device or installs timers.
    void Bind(Moho::ui::GameHud& game,bool visiblePlay,Device* device=nullptr) {
        if (hud) throw std::logic_error("Controller already bound");
        hud=&game;
        interactive=visiblePlay;
        injected=device;
    }
    bool Active() const { return active; }
    const Moho::CJoyEventMapper* Mapper() const { return source?source->joystick.Mapper():nullptr; }
    bool Focused() const { return active && panel->Focused(); }
    const Moho::ui::HudCommandScene* Layout() const { return panel?&panel->Layout():nullptr; }

    // The original keyboard and mouse dispatch must still receive this event.
    void Observe(Window::Input message) {
        if (message.type==WM_KILLFOCUS || message.type==WM_CANCELMODE) {
            if (source) Release(true);
            return;
        }
        if (!active) return;
        switch (message.type) {
        case WM_MOUSELEAVE:mouseInside=false;return;
        case WM_MOUSEMOVE:
            if (short(LOWORD(message.point))==controls.x && short(HIWORD(message.point))==controls.y) return;
            break;
        case WM_KEYDOWN:case WM_SYSKEYDOWN:
            if (message.point&(LPARAM(1)<<30)) return;
            break;
        case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:case WM_MBUTTONDBLCLK:case WM_MOUSEWHEEL:break;
        default:return;
        }
        Release(false);
    }
    void Begin(bool locked,std::uint64_t now=GetTickCount64()) {
        frameBlocked=locked;
        if (!Available()) {
            if (source && !suspended) Release(true);
            return;
        }
        if (!timers) Start(now);
        suspended=false;
        timers->Advance(now,controls.v.controller);
    }
    bool Advance(bool over,bool locked,float elapsed) {
        frameBlocked=locked;
        sampled=false;
        if (source && !suspended) {
            if (!Available()) Release(true);
            else {
                SampleWorld();
                auto& stick=source->joystick;
                stick.Dispatch();
                if (needNeutral && !suspended) {
                    if (auto* pad=stick.GetController();pad && Neutral(*pad)) {
                        stick.OnTimer(Joystick::DoubleClickTimer);
                        needNeutral=false;
                    }
                }
                if (!suspended) stick.Update(elapsed);
                if (active && !Warning() && !panel->Tick(s.receiver.tick,s.receiver.fraction,elapsed))
                    throw std::runtime_error("Controller tick "+panel->Error());
            }
        }
        bool hover=controls.WorldHover(over,locked || Focused() || Warning() || (active && Blocked()));
        if (!active || !sampled) controls.SampleCursor(hover);
        return hover;
    }
    void Draw(Moho::PrimBatcher& batch) {
        if (active && !Blocked() && !Warning() && !panel->Draw(batch))
            throw std::runtime_error("Controller draw "+panel->Error());
    }
};
} // namespace stockplay
