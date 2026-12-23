#include "UserWorldInput.h"
#include "WorldViewPad.h"
#include "SessionListeners.h"
#include "UserWorldCursor.h"
#include "UserCommandMode.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
UserWorldInput::UserWorldInput(UserWorldView& view,WorldOrderServices& services,CScriptObject& control)
    : UserWorldInput(view,services,control,true) {}

UserWorldInput::UserWorldInput(UserWorldView& view,WorldOrderServices& services,CScriptObject& control,
                               bool attach)
    : mView(view),mOrders(view.mOrders),mServices(services),mControl(&control) {
    if (!attach) return;
    mSessionListeners=std::make_unique<SessionListeners>(*this);
    mOrders.view.world=this;
}

UserWorldInput::~UserWorldInput() {
    mSessionListeners.reset();
    if (mOrders.view.world==this) mOrders.view.world=nullptr;
}

void UserWorldInput::UpdatePatrol(const WorldCursor& cursor) {
    canConvert=false;
    // The graph picked at view +0x7d4 is checked again at +0x7ac from
    // the adjusted event receiver (0xc22534, 0xc2256d). Keep the explicit
    // flag for callers that supply their own command cursor.
    if ((mGraph || showPatrol) && (cursor.hoveredCommand>>24)!=0xff) {
        if (auto* cmd=mOrders.commands.Find(cursor.hoveredCommand)) {
            auto mode=GetUserCommandMode(mOrders.view.lua);
            auto selected=mOrders.Selected();
            if (mView.CanPatrol(selected,cmd)) {
                if (!mServices.controller) {
                    const auto* key=mode.name=="order"?"patrol_convert_left_pc":"patrol_convert_right_pc";
                    auto message=text?text("worldview",key):std::string(key);
                    auto p=cursor.feedback;
                    if (mServices.message) mServices.message(p,message.c_str(),~0u,-1.f,false);
                    else StartUserCursorText(mOrders.view.lua,p.x,p.y,message.c_str(),~0u,-1.f,false);
                }
                canConvert=true;
            }
        }
    }
    if (!canConvert) StopUserCursorText(mOrders.view.lua);
}

void UserWorldInput::CaptureGesture(Gesture kind,const MauiEvent& event,const WorldOrderEvent& order) {
    if (kind==Gesture::Edit && !capture) {
        BeginEdit(event,order.commandId);
        return;
    }
    if (kind==Gesture::Place && !capture) {
        BeginBuild(event);
        return;
    }
    if (kind==Gesture::Select && !capture) {
        BeginSelection(event,order);
        return;
    }
    if (kind==Gesture::SelectSimilar && !capture) {
        DoubleClick(event.modifiers);
        return;
    }
    if (!capture) throw std::logic_error("world input gesture service missing");
    capture(kind,event,order);
}

bool UserWorldInput::PressPrimary(const MauiEvent& event,const WorldCursor& cursor) {
    if (mServices.dragging) {
        mServices.CycleFormation();
        return true;
    }
    primary.last=event.type;
    if (event.type==MET_ButtonPress)
        primary.event=mView.PrimaryEvent(cursor,event.modifiers);
    switch (primary.event.kind) {
    case WorldOrderEvent::None: return false;
    case WorldOrderEvent::Select:
        if (event.type==MET_ButtonDClick) {
            if (cursor.target.Get() && !cameraMode)
                CaptureGesture(Gesture::SelectSimilar,event,primary.event);
        } else if (!cameraMode)
            CaptureGesture(Gesture::Select,event,primary.event);
        else if (!cameraName.empty())
            CaptureGesture(Gesture::Camera,event,primary.event);
        return true;
    case WorldOrderEvent::Command:
        break;
    default:
        if (event.type==MET_ButtonDClick) return false;
        if (primary.event.kind==WorldOrderEvent::Edit) {
            CaptureGesture(Gesture::Edit,event,primary.event);
            return true;
        }
        if (primary.event.kind==WorldOrderEvent::Place || primary.event.kind==WorldOrderEvent::Build) {
            CaptureGesture(Gesture::Place,event,primary.event);
            return true;
        }
        break;
    }
    mView.DispatchPair(primary.event,primary.last,accept.event,accept.last,mServices);
    return true;
}

WorldCamera& UserWorldInput::Camera() const {
    if (!camera) throw std::logic_error("world view camera missing");
    return *camera;
}

void UserWorldInput::CapturePointer(bool enabled) {
    if (mouse.absolute || enabled==mouse.captured) return;
    mouse.captured=enabled;
    if (enabled) mouse.deltaX=mouse.deltaY=0;
    Camera().CapturePointer(enabled);
}

void UserWorldInput::StopTurning() {
    if (mouse.turning && !mouse.allowFar && mouse.resetOnExit) Camera().Reset();
    mouse.turning=false;
    CapturePointer(false);
}

void UserWorldInput::Motion(const WorldCursor& cursor) {
    auto point=cursor.feedback;
    if (mouse.alternate) {
        CapturePointer(mouse.space);
        if (mouse.space) {
            float scale=mouse.slow?.05f:.25f;
            Camera().Pan(scale*mouse.deltaX,scale*mouse.deltaY);
            mouse.deltaX=mouse.deltaY=0;
        }
        mouse.previousX=point.x;mouse.previousY=point.y;
        return;
    }
    if (!mouse.rotateAllowed || !mouse.space ||
        (!mouse.allowFar && !(Camera().Distance()<mouse.maxDistance)) || mouse.blocked) {
        StopTurning();
    } else if (mouse.inside) {
        if (mouse.turning) {
            CapturePointer(true);
            if (mouse.absolute)
                Camera().Orbit(point.x-mouse.previousX,point.y-mouse.previousY);
            else Camera().Orbit(float(mouse.deltaX),float(mouse.deltaY));
            mouse.deltaX=mouse.deltaY=0;
            mouse.rotated=true;
        } else mouse.turning=true;
        mouse.previousX=point.x;mouse.previousY=point.y;
    }
    Camera().SetPointer(point.x,point.y);
}

void UserWorldInput::Wheel(const MauiEvent& event,const WorldCursor& cursor) {
    if (!event.wheelDelta) return;
    if (mouse.alternate) {
        auto steps=std::int64_t(event.wheelRotation)/event.wheelDelta;
        Camera().Adjust(float(steps)*-.2f);
    } else if (!cameraMode) {
        Camera().SetPointer(cursor.feedback.x,cursor.feedback.y);
        Camera().Zoom(float(event.wheelRotation)/float(event.wheelDelta));
    }
}

bool UserWorldInput::Analog(const MauiEvent& event) {
    const int x=event.joystickX,y=event.joystickY;
    switch (event.axis) {
    case EMJA_LeftThumbstick: {
        stick.leftMoving=x || y;
        if (!stick.leftMoving) {
            stick.small=true;
            stick.large=false;
            stick.focus.Set(nullptr);
        } else {
            const float a=std::fabs(event.sampleX*(1.f/32767.f));
            const float b=std::fabs(event.sampleY*(1.f/32767.f));
            stick.small=!(a>stick.low || b>stick.low);
            stick.large=a>stick.high || b>stick.high;
        }
        if (stick.waitLeft) {
            if (!stick.leftMoving) stick.waitLeft=false;
            return true;
        }
        stick.leftX=event.joystickX;stick.leftY=event.joystickY;
        // The x86 sum is signed 32-bit even when both axes are at minimum.
        std::int64_t sum=std::int64_t(x)*x+std::int64_t(y)*y;
        if (sum>0x7fffffff) sum-=0x100000000LL;
        float strength=stick.proportional?float(sum)*(1.f/(32767.f*32767.f)):1.f;
        Camera().SetStickStrength(strength);
        return true;
    }
    case EMJA_RightThumbstick:
        if (stick.waitRight) {
            if (!x && !y) stick.waitRight=false;
            return true;
        }
        stick.rightY=event.joystickY;
        if (stick.rotate || stick.allowRotate) {
            int value=std::abs(x)>(stick.rotate?500:20000)?x:0;
            stick.turnX=std::int16_t(stick.invertX?-value:value);
        }
        if (stick.rotate) {
            stick.turnY=event.joystickY;
            stick.zoom=0;
        } else stick.zoom=event.joystickY;
        return true;
    case EMJA_LeftTrigger: {
        bool down=(event.modifiers&0x100)!=0;
        if (stick.leftTrigger!=down) {
            stick.leftTrigger=down;
            if (leftTrigger) leftTrigger(down);
        }
        return true;
    }
    case EMJA_RightTrigger: {
        bool down=(event.modifiers&0x200)!=0;
        if (down!=stick.rightTrigger) {
            stick.rightTrigger=stick.armed=down;
            if (down && startTimer) startTimer(Timer::Trigger,500);
        }
        return true;
    }
    default:
        return false;
    }
}

bool UserWorldInput::IsObserver() const {
    unsigned id=mOrders.view.army;
    return id>=mOrders.armies.size() || !mOrders.armies[id];
}

void UserWorldInput::StopTimers() {
    if (stopTimer) {
        stopTimer(Timer::Accept);
        stopTimer(Timer::Context);
    }
}

bool UserWorldInput::ContextMouse(const MauiEvent& event,const WorldCursor& cursor) {
    if (event.type==MET_ButtonPress || event.type==MET_ButtonDClick) {
        context.last=event.type;
        context.event=mView.ContextEvent(cursor,event.modifiers,mServices,false);
        if (startTimer) startTimer(Timer::Context,contextDelay);
        return false;
    }
    if (event.type!=MET_ButtonRelease) return false;
    StopTimers();
    if (areaSelection) {
        CancelArea();
        return true;
    }
    if ((cursor.hoveredCommand>>24)!=0xff && (event.modifiers&3)==3 && !IsObserver()) {
        if (auto* cmd=mOrders.commands.Find(cursor.hoveredCommand)) {
            // Keep a snapshot while per-unit prediction edits invalidate the member cache.
            auto members=cmd->Members(mOrders.entities);
            for (auto& item:members) {
                auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
                if (!unit) continue;
                if (cmd->Type()==UNITCOMMAND_BuildMobile && unit->HasCategory(mOrders.rules,"ESCAPEPOD"))
                    continue;
                mOrders.Remove(cmd,unit);
            }
        }
    } else if (context.event.kind!=WorldOrderEvent::None && !mouse.captured)
        mView.Dispatch(context.event,mServices,context.last==MET_ButtonDClick);
    mServices.ResetFormation();
    return false;
}

bool WorldController::OverlayActive() const { return overlayVisible && !overlaySuppressed; }

bool WorldController::BlocksCancel() const {
    if (thirdActive) return thirdBlock;
    if (secondActive) return secondBlock;
    return firstBlock;
}

void UserWorldInput::DisarmTrigger() {
    if (stick.rightTrigger && stick.armed) stick.armed=false;
}

void UserWorldInput::PlayCue() {
    if (!pad.cue.empty() && mServices.sound) mServices.sound(pad.cue.c_str());
}

void UserWorldInput::Deselect() {
    mOrders.Select({},true);
}

void UserWorldInput::ToggleTarget(UserEntity* target) {
    if (!target || !mView.MatchesArmy(*target)) return;
    UserSelection next;
    for (auto& entry:mOrders.view.selected)
        if (auto* entity=entry.second.Get()) next.try_emplace(entity,entity);
    if (!next.erase(target)) next.try_emplace(target,target);
    mOrders.Select(next,true);
    PlayCue();
}

void UserWorldInput::Shortcut(EMauiJoystickButton button) {
    struct Key { unsigned slot; const char* name; ERuleBPUnitCommandCaps cap; };
    static constexpr Key keys[]{
        {0,"RULEUCC_Patrol",RULEUCC_Patrol},{3,"RULEUCC_Attack",RULEUCC_Attack},
        {1,"RULEUCC_Reclaim",RULEUCC_Reclaim},{2,"RULEUCC_Capture",RULEUCC_Capture}
    };
    const auto& key=keys[int(button)-int(EMJB_DPadUp)];
    if (pad.UseShortcut(key.slot,key.name,key.cap,mOrders.Selected()))
        mView.StartControllerOrder(mServices,key.name,button==EMJB_DPadDown);
}

bool WorldController::UseShortcut(unsigned slot,const char* name,ERuleBPUnitCommandCaps cap,
                                  const UserSelection& selected) const {
    if (selected.empty()) return false;
    unsigned caps=unsigned(RULEUCC_Invalid);
    for (auto& item:selected) {
        auto* unit=static_cast<UserUnit*>(item.second.Get());
        unsigned value=unit->mUnitVariable.mAttributes.mCommandCaps;
        caps=caps==unsigned(RULEUCC_Invalid)?value:caps&value;
    }
    // The HUD receives the common mask to refresh icons and confirm availability.
    return shortcut?shortcut(slot,name,caps):(caps&cap)!=0;
}

bool UserWorldInput::PressPad(const MauiEvent& event,const WorldCursor& cursor) {
    if (event.button>=EMJB_A && event.button<=EMJB_Y) DisarmTrigger();
    switch (event.button) {
    case EMJB_A:
        if (pad.OverlayActive() && pad.overlayAccept) {
            if (!pad.acceptOverlay) throw std::logic_error("world view overlay missing");
            pad.acceptOverlay();
            return true;
        }
        accept.last=event.type;
        accept.event=mView.SecondaryEvent(cursor,event.modifiers);
        switch (accept.event.kind) {
        case WorldOrderEvent::None:
            if (startTimer) startTimer(Timer::Accept,pad.acceptDelay);
            return false;
        case WorldOrderEvent::Command:
            if (!mOrders.view.selected.empty()) {
                auto selected=mOrders.Selected();
                mServices.SetFormationDragging(selected,true);
            }
            break;
        case WorldOrderEvent::Place:
            CaptureGesture(Gesture::Place,event,accept.event);
            break;
        case WorldOrderEvent::Select:
            mouse.inside=true;
            CaptureGesture(Gesture::Select,event,accept.event);
            if (startTimer) startTimer(Timer::Accept,pad.acceptDelay);
            break;
        case WorldOrderEvent::Edit:
            CaptureGesture(Gesture::Edit,event,accept.event);
            break;
        default:
            return false;
        }
        return true;
    case EMJB_B:
        if (pad.BlocksCancel()) return true;
        cancel.last=event.type;
        cancel.event=mView.CancelEvent(cursor,event.modifiers);
        return cancel.event.kind!=WorldOrderEvent::None || !mOrders.view.selected.empty();
    case EMJB_X:
        action.last=event.type;
        action.event=mView.ContextEvent(cursor,event.modifiers,mServices,true);
        if (action.event.kind!=WorldOrderEvent::Place && startTimer)
            startTimer(Timer::Context,contextDelay);
        if (action.event.kind==WorldOrderEvent::Place) CaptureGesture(Gesture::Place,event,action.event);
        return true;
    case EMJB_Y:
        select.last=event.type;
        select.event=mView.SelectionEvent(cursor,event.modifiers);
        return true;
    case EMJB_DPadUp:case EMJB_DPadDown:case EMJB_DPadLeft:case EMJB_DPadRight:
        Shortcut(event.button);
        return true;
    case EMJB_LeftThumb:case EMJB_RightThumb:
        return true;
    default: return false;
    }
}

bool UserWorldInput::ReleasePad(const MauiEvent& event,const WorldCursor& cursor) {
    auto dispatch=[&](const Button& button) {
        mView.Dispatch(button.event,mServices,button.last==MET_JoystickButtonDClick);
    };
    auto command=[&](const char* text) {
        if (!pad.command) throw std::logic_error("world view command console missing");
        pad.command(text);
    };
    switch (event.button) {
    case EMJB_A:
        StopTimers();
        if (areaSelection) CancelArea();
        else if (stick.rightTrigger) {
            if (!pad.OverlayActive()) ToggleTarget(cursor.target.Get());
        } else if (accept.event.kind!=WorldOrderEvent::None) {
            dispatch(accept);
            PlayCue();
            mServices.ResetFormation();
        }
        return true;
    case EMJB_B:
        PlayCue();
        if (stick.rightTrigger) {
            return pad.cycleGroup?pad.cycleGroup():CycleIdleFactory();
        }
        if (cancel.event.kind==WorldOrderEvent::None) Deselect();
        else dispatch(cancel);
        return true;
    case EMJB_X:
        StopTimers();
        if (pad.areaMode==2) CancelArea();
        else if (action.event.kind!=WorldOrderEvent::None) {
            dispatch(action);
            if (action.event.kind==WorldOrderEvent::Command && action.event.action==RULEUCC_Attack) {
                if (mServices.sound) mServices.sound("SC2/UI/Controller/snd_UI_controler_Mouse_Click_attack");
            } else if (action.event.kind==WorldOrderEvent::Command && action.event.action==RULEUCC_Move) {
                bool move=mView.CanMove();
                if (mServices.sound) mServices.sound(move?"SC2/UI/Controller/snd_UI_controler_Mouse_Click_move":
                    "SC2/UI/Controller/snd_UI_controler_Click_error");
            } else PlayCue();
        }
        return true;
    case EMJB_Y: return true;
    case EMJB_LeftShoulder:
        if (!pad.suppressShoulder && pad.releaseShoulder) pad.releaseShoulder();
        return false;
    case EMJB_RightShoulder:
        command("UI_SelectByCategory +inview +selectengineerslast LAND MOBILE, AIR MOBILE, NAVAL MOBILE");
        PlayCue();
        return true;
    case EMJB_LeftThumb:
        Deselect();
        command("UI_SelectByCategory +nearest +goto COMMAND");
        command("UI_TrackUnit WorldCamera");
        PlayCue();
        return true;
    case EMJB_RightThumb:
        stick.turnY=stick.turnX=stick.zoom=0;
        stick.rotate=!stick.rotate;
        if (pad.rotationChanged) pad.rotationChanged(stick.rotate);
        PlayCue();
        return true;
    default: return false;
    }
}

void UserWorldInput::CancelArea() {
    areaSelection=false;
    pad.areaMode=0;
    WorldViewPad::held=0;
    if (cancelArea) cancelArea();
}

bool UserWorldInput::Handle(const MauiEvent& event,const WorldCursor& cursor) {
    return DispatchInput(event,cursor,nullptr);
}

bool UserWorldInput::Handle(const MauiEvent& event,WorldCursorState& state) {
    return DispatchInput(event,state.current,&state);
}

bool UserWorldInput::DispatchInput(const MauiEvent& event,const WorldCursor& cursor,WorldCursorState* state) {
    if (event.type==MET_MouseEnter) mouse.inside=true;
    if (event.type==MET_MouseExit) {
        if (!mServices.controller) mouse.inside=false;
        StopTurning();
        if (mServices.dragging) mServices.ResetFormation();
    }
    // A mouse exit can drop capture. Sample after that transition, before
    // Maui or the active drag sees the event (0xc2250f).
    if (state && !mouse.captured && !state->freeze && !mServices.controller)
        UpdateCursor(*state,{float(event.x),float(event.y)});
    else
        mOrders.SetWorldCursor(cursor.position,cursor.target.Get(),cursor.feedback);
    if (mDrag && HandleSelection(event)) return true;
    if (mBuild && HandleBuild(event,cursor)) return true;
    if (mEdit && HandleEdit(event,cursor)) return true;
    auto* control=mControl.Get();
    if (!control) return false;
    if (HandleMauiEvent(*control,event,repeater)) return true;
    if (!mControl.Get()) return false;
    UpdatePatrol(cursor);
    if (event.type==MET_JoystickAnalogMotion) return Analog(event);
    if (event.type==MET_JoystickButtonPress) return PressPad(event,cursor);
    if (event.type==MET_JoystickButtonRelease) return ReleasePad(event,cursor);
    if (event.type==MET_JoystickButtonHeld) {
        if (event.button==EMJB_RightShoulder && pad.holdRightShoulder) pad.holdRightShoulder(true);
        return false;
    }
    if (event.type==MET_JoystickButtonDClick) {
        if (event.button==EMJB_A) {
            if (pad.expandSelection) pad.expandSelection();
            else ExpandCurrentSelection();
        } else if (event.button==EMJB_RightThumb) {
            Camera().Reset();
            PlayCue();
        }
        return false;
    }
    if (event.type==MET_MouseMotion) {
        Motion(cursor);
        return true;
    }
    if (event.type==MET_WheelRotation) {
        Wheel(event,cursor);
        return true;
    }
    if (event.type==MET_ButtonPress && event.keyCode==2) {
        CaptureGesture(Gesture::Pan,event,WorldOrderEvent(cursor,event.modifiers));
        return false;
    }
    if (event.keyCode==3) return ContextMouse(event,cursor);
    if ((event.type==MET_ButtonPress || event.type==MET_ButtonDClick) && event.keyCode==1)
        return PressPrimary(event,cursor);
    return false;
}
} // namespace Moho
