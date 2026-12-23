#include "MauiFrameInput.h"
#include "MauiFrame.h"
#include "MauiDragger.h"
#include "MauiInputCapture.h"
#include "Joystick.h"
#include "LuaUtility.h"
#include "UIScene.h"
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
ScopedWeakPtr<CScriptObject> hovered;
MauiSceneTarget* sceneHover=nullptr;
bool captured=false;

int Pixel(float value) {
    return value>=-0x1p31f && value<0x1p31f ? int(value):std::numeric_limits<int>::min();
}
MauiSceneTarget* PickScene(const MauiMouseHost& host,float x,float y,bool secondary) {
    auto* e=ui::PickSceneControl(host.scenes,Pixel(x),Pixel(y),secondary);
    return e && host.resolve ? host.resolve(*e):nullptr;
}

void NotifyButtonPress(lua_State* L,const MauiMouseEvent& input) {
    if (!L) return;
    struct Stack {
        lua_State* L;
        int top;
        ~Stack() { lua_settop(L,top); }
    } stack{L,lua_gettop(L)};
    auto module=LuaImport(L,"/lua/ui/uimain.lua");
    if (!module.Push() || !lua_istable(L,-1)) return;
    lua_getfield(L,-1,"OnMouseButtonPress");
    lua_newtable(L);
    lua_pushstring(L,input.ButtonDown()?"ButtonPress":"ButtonDClick");
    lua_setfield(L,-2,"Type");
    lua_pushnumber(L,float(input.x));
    lua_setfield(L,-2,"x");
    lua_pushnumber(L,float(input.y));
    lua_setfield(L,-2,"y");
    // 0x9b7717 continues with the normal button delivery on script errors.
    lua_pcall(L,1,0,0);
}
} // namespace

void MauiSceneTarget::AcquireKeyboardFocus(bool block) { MAUI_SetSceneKeyboardFocus(this,block); }
void MauiSceneTarget::AbandonKeyboardFocus() {
    if (MAUI_SceneKeyboardFocus()==this) MAUI_SetSceneKeyboardFocus(nullptr,true);
}
MauiSceneTarget::~MauiSceneTarget() {
    if (sceneHover==this) sceneHover=nullptr;
    // 0xb116c1 switches to the base vtable before releasing keyboard focus.
    onKeyboardFocusChange={};
    AbandonKeyboardFocus();
}

MauiFrameInput::~MauiFrameInput() {
    hovered.Set(nullptr);
    captured=false;
    sceneHover=nullptr;
}
void MauiFrameInput::CapturePointer(bool value) {
    if (value==captured) return;
    if (capture) capture(value);
    captured=value;
}
CMauiControl* MauiFrameInput::HoveredControl() { return static_cast<CMauiControl*>(hovered.Get()); }
MauiSceneTarget* MauiFrameInput::HoveredScene() { return sceneHover; }
bool MauiFrameInput::HasCapture() { return captured; }

void MauiFrameInput::RefreshHover(const MauiMouseHost& host) {
    if (!host.position) return;
    auto [x,y]=host.position();
    auto* next=PickScene(host,x,y,true);
    if (next==sceneHover) return;
    if (sceneHover && sceneHover->handle) {
        auto exit=MAUI_MakePointerEvent();
        exit.type=MET_MouseExit;
        sceneHover->handle(exit);
    }
    if (next && next->handle) {
        auto enter=MAUI_MakePointerEvent();
        enter.type=MET_MouseEnter;
        next->handle(enter);
    }
    sceneHover=next;
}

void MauiFrameInput::HandleMouse(MauiMouseEvent& input,const MauiMouseHost& host) {
    if (disabled) return;
    auto e=MAUI_MakePointerEvent();
    int x=input.x,y=input.y;
    const bool convert=input.message==MauiMouseMessage::Wheel && host.screenToClient;
    if (convert) host.screenToClient(x,y);
    e.x=float(x);e.y=float(y);
    e.modifiers=input.Modifiers();

    auto& captures=MAUI_InputCaptures();
    MauiSceneTarget* scene=nullptr;
    ScopedWeakPtr<CScriptObject> hit;
    if (captures.Any() && captures.Current()) {
        if (auto* root=captures.Current()) hit.Set(root->Pick(e.x,e.y));
    } else {
        scene=PickScene(host,e.x,e.y,!convert);
        hit.Set(mFrame.Pick(e.x,e.y));
    }
    if (!hit.Get()) hit.Set(captures.Any()?captures.Current():&mFrame);
    auto target=[&](){ return static_cast<CMauiControl*>(hit.Get()); };
    if (target() && target()->mRootFrame!=&mFrame) return;
    if (scene && host.sceneRoot!=&mFrame) return;

    if (target()!=HoveredControl()) {
        if (auto* old=HoveredControl()) {
            e.type=MET_MouseExit;
            e.control.Set(old);
            old->Dispatch(e);
        }
        if (auto* next=target()) {
            e.type=MET_MouseEnter;
            e.control.Set(next);
            next->Dispatch(e);
        }
        hovered=hit;
    }
    if (sceneHover!=scene) {
        if (sceneHover && sceneHover->handle) {
            e.type=MET_MouseExit;
            e.control.Set(HoveredControl());
            sceneHover->handle(e);
        }
        if (scene && scene->handle) {
            e.type=MET_MouseEnter;
            e.control.Set(target());
            scene->handle(e);
        }
        sceneHover=scene;
    }

    auto dispatch=[&](MauiSceneTarget* receiver,CMauiControl* fallback) {
        if (receiver) {
            if (receiver->handle) receiver->handle(e);
        } else if (fallback) fallback->Dispatch(e);
    };
    if (input.ButtonDown() || input.ButtonDClick()) {
        if (auto* focus=MAUI_KeyboardFocus()) {
            if (focus!=target()) focus->OnLoseKeyboardFocus();
        } else if (auto* focus=MAUI_SceneKeyboardFocus();focus && focus!=scene) {
            if (focus->onLoseKeyboardFocus) focus->onLoseKeyboardFocus();
            else focus->AbandonKeyboardFocus();
        }
        NotifyButtonPress(host.userState?host.userState:mFrame.Table().State(),input);
        if (!target()) return;
        e.type=input.ButtonDown()?MET_ButtonPress:MET_ButtonDClick;
        e.keyCode=input.GetButton();
        e.control.Set(target());
        dispatch(scene,HoveredControl());
    } else if (input.ButtonUp()) {
        e.type=MET_ButtonRelease;
        e.keyCode=input.GetButton();
        e.control.Set(target());
        auto* drag=MAUI_GetDragger();
        if (drag && MAUI_DragKey()==e.keyCode) {
            drag->OnRelease(e);
            MAUI_SetDragger(nullptr,nullptr,&e);
        } else dispatch(!drag && host.releaseTarget ? host.releaseTarget:scene,target());
    } else if (input.message==MauiMouseMessage::Motion) {
        e.type=MET_MouseMotion;
        e.control.Set(target());
        if (auto* drag=MAUI_GetDragger()) drag->OnMove(e);
        else {
            CapturePointer(false);
            dispatch(scene,target());
        }
        if (host.trackMotion && host.trackMotion() && host.onMotion) host.onMotion(e.x,e.y);
    } else if (input.wheelRotation) {
        if (!target()) return;
        e.type=MET_WheelRotation;
        e.wheelRotation=input.wheelRotation;
        e.wheelDelta=input.wheelDelta;
        e.control.Set(target());
        dispatch(scene,target());
    } else input.skipped=true;
}

void MauiFrameInput::HandleKey(MauiKeyEvent& input) {
    if (disabled) return;
    if (input.type!=MET_KeyDown && input.type!=MET_KeyUp && input.type!=MET_Char) return;
    auto e=MAUI_MakePointerEvent();
    e.type=input.type;
    e.keyCode=input.keyCode;
    e.rawKeyCode=input.rawKeyCode;
    e.modifiers=(input.shift?1u:0u)|(input.control?2u:0u)|(input.alt?4u:0u);
    if (auto* focus=MAUI_KeyboardFocus()) {
        e.control.Set(focus);
        if (!focus->HandleEvent(e)) input.skipped=true;
    } else if (auto* scene=MAUI_SceneKeyboardFocus()) {
        if (!scene->handle || !scene->handle(e)) input.skipped=true;
    } else if (auto& stack=MAUI_InputCaptures();stack.Any()) {
        // Capture consumes the message even if the top has expired or its
        // handler returns false. Key events never bubble to the parent.
        if (auto* target=stack.Current()) {
            e.control.Set(target);
            target->HandleEvent(e);
        }
    } else input.skipped=true;
}

bool MAUI_MakeJoystickEvent(MauiEvent& e,const JoystickEvent& input) {
    using Pad=gpg::ial::Controller;
    const auto& state=input.state;
    e=MAUI_MakePointerEvent();
    e.modifiers=(state.buttons[Pad::A]?0x400u:0u) |
                (state.buttons[Pad::RightShoulder]?0x80u:0u) |
                (state.buttons[Pad::LeftShoulder]?0x40u:0u) |
                (state.rightTrigger.value>50?0x200u:0u) |
                (state.leftTrigger.value>50?0x100u:0u);
    switch (input.type) {
    case Joystick::Press:
    case Joystick::Release:
    case Joystick::DoubleClick:
    case Joystick::Hold:
        e.type=input.type==Joystick::Press ? MET_JoystickButtonPress:
               input.type==Joystick::Release ? MET_JoystickButtonRelease:
               input.type==Joystick::DoubleClick ? MET_JoystickButtonDClick:MET_JoystickButtonHeld;
        e.keyCode=input.button;
        e.button=EMauiJoystickButton(input.button);
        if (input.type==Joystick::Release && e.button==EMJB_A) e.modifiers|=0x400;
        break;
    case Joystick::Stick:
        e.type=MET_JoystickAnalogMotion;
        if (input.stick==0 || input.stick==1) {
            const bool left=input.stick==0;
            e.axis=left ? EMJA_LeftThumbstick:EMJA_RightThumbstick;
            auto stick=left ? state.left:state.right;
            auto raw=left ? state.rawLeft:state.rawRight;
            e.joystickX=stick.x;e.joystickY=stick.y;
            e.sampleX=raw.x;e.sampleY=raw.y;
        }
        break;
    case Joystick::Trigger:
        e.type=MET_JoystickAnalogMotion;
        if (input.trigger==0) { e.axis=EMJA_LeftTrigger;e.trigger=state.leftTrigger.value; }
        if (input.trigger==1) { e.axis=EMJA_RightTrigger;e.trigger=state.rightTrigger.value; }
        break;
    case Joystick::Connect: e.type=MET_JoystickConnected;break;
    case Joystick::Disconnect: e.type=MET_JoystickDisconnected;break;
    case Joystick::Idle: e.type=MET_JoystickIdleBeat;e.idleTime=input.time;break;
    case Joystick::Resume: e.type=MET_JoystickWakeIdle;e.idleTime=input.time;break;
    default:return false;
    }
    return true;
}

void MauiFrameInput::HandleJoystick(const JoystickEvent& input) {
    if (disabled) return;
    MauiEvent e;
    if (!MAUI_MakeJoystickEvent(e,input)) return;
    auto* focus=MAUI_JoystickFocus();
    auto* scene=joystickFocus;
    if (!focus && !scene) return;
    e.control.Set(focus);
    auto* drag=MAUI_GetDragger();
    if (drag && e.type==MET_JoystickButtonRelease && e.keyCode==MAUI_DragKey()) {
        drag->OnRelease(e);
        MAUI_SetDragger(nullptr,nullptr,&e);
        return;
    }
    if (scene && (!scene->handle || scene->handle(e) || scene->mode!=1)) return;
    if (auto* target=static_cast<CMauiControl*>(e.control.Get())) target->Dispatch(e);
}
} // namespace Moho
