#include "CameraImpl.h"
#include "CameraCurve.h"
#include "CameraLua.h"
#include "DebugDraw.h"
#include "Joystick.h"
#include "IndicatorConsole.h"
#include "LuaUtility.h"
#include "Orientation.h"
#include "STIMap.h"
#include "../gpg/FloatExp.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace Moho {
float CameraMinNearClipNIS=2.5f;
namespace {
constexpr float radians=.01745329238474369f;
constexpr float pi=3.1415927410125732f;
constexpr float infinity=std::numeric_limits<float>::infinity();

double ZoomLog(float value,bool single) {
    // FYL2X keeps the logarithm on the x87 stack until the reciprocal
    // multiplication rounds it at the current camera precision.
    constexpr float reciprocal=1.4426950216293335f;
    unsigned short saved;
    __asm__ volatile("fnstcw %0" : "=m"(saved));
    const unsigned short control=(saved&~0x0300u)|(single?0:0x0200u);
    double result;
    __asm__ volatile("fldcw %3\n\tflds %1\n\tfldln2\n\tfxch %%st(1)\n\t"
                     "fyl2x\n\tfmuls %2\n\tfstpl %0\n\tfldcw %4"
                     : "=&m"(result) : "m"(value),"m"(reciprocal),"m"(control),"m"(saved)
                     : "st","st(1)");
    return result;
}

} // namespace

double CameraZoomLog(float value) { return ZoomLog(value,false); }

float CameraImpl::ZoomFraction() const {
    const float lo=float(std::log(double(controller?settings.controllerNearZoom:settings.nearZoom)));
    const float hi=float(std::log(double(MaxDistance())));
    const float value=float(std::log(double(distance)));
    return (std::max(lo,std::min(hi,value))-lo)/(hi-lo);
}

void CameraImpl::UpdateFov() {
    if (lockFov) return;
    fov=(settings.nearFov+ZoomFraction()*(settings.farFov-settings.nearFov))*radians;
}

void CameraImpl::ClampFocus() {
    const auto area=defeated ? gpg::Rect2i{0,0,mapWidth,mapHeight} : playable;
    const float limit=MaxDistance(false,true);
    const float fraction=std::max(0.f,std::min(limit,distance))/limit;
    const float halfX=fraction*(float(area.x1-area.x0)*.5f);
    const float halfZ=fraction*(float(area.y1-area.y0)*.5f);
    auto adjust=[&](float value,int low,int high,float half) {
        float lo=float(low),hi=float(high);
        if (settings.adjustClamp) {
            const float middle=float(low+(high-low)/2);
            if (value<middle) {
                const float inside=lo+settings.clampFactor*half;
                if (value<inside) {
                    const float t=(std::max(lo,value)-lo)/(inside-lo);
                    value=std::min(middle,(lo+half)+t*(inside-(lo+half)));
                }
            } else {
                const float inside=hi-settings.clampFactor*half;
                if (value>inside) {
                    const float t=(std::min(hi,value)-inside)/(hi-inside);
                    value=std::max(middle,inside+t*((hi-half)-inside));
                }
            }
        }
        if (!controller) { lo+=half; hi-=half; }
        return std::max(lo,std::min(hi,value));
    };
    goal.x=adjust(goal.x,area.x0,area.x1,halfX);
    goal.z=adjust(goal.z,area.y0,area.y1,halfZ);
}

void CameraImpl::AlignFocus(const STIMap& map) {
    if (lockFocus) return;
    auto hit=map.TraceSurface({focus,draw::Direction(yaw,pitch),-infinity,infinity});
    if (HasCoordinates(hit)) focus=hit;
}

void CameraImpl::AdvanceMouse(const STIMap& map,float elapsed) {
    Advance(map,1,elapsed);
}

void CameraImpl::Advance(const STIMap& map,float fraction,float elapsed) {
    tracking.terrain=&map;
    tracking.elapsed+=elapsed;
    shake.Advance(elapsed);
    AdvanceTarget(fraction,elapsed);
    if (tracking.duration>0) {
        AdvanceTransition(fraction);
        return;
    }
    if (!lockFocus) {
        const float old=distance;
        if (!controller || !controls.zoomSlowDown || pad.mouseMode) {
            // Preserve x87 rounding at each stage of the log-space
            // interpolation. Even a stationary zoom makes this round trip.
            auto zoom=[&](auto current,auto target) {
                const auto gap=target-current;
                const auto speed=controller && !pad.mouseMode
                    ? (decltype(current)(pad.zoomScale)*settings.zoomRate*std::fabs(gap)+settings.minimumRate)*controls.joyZoomSpeed
                    : std::fabs(gap)*settings.zoomRate+settings.minimumRate;
                const float rate=float(speed*elapsed);
                const float step=std::copysign(std::min(float(std::fabs(gap)),rate),float(gap));
                constexpr float ln2=.6931471824645996f;
                if (controller && controls.zoomSlowDown)
                    return float(gpg::ExpX87((step+float(current))*ln2,singlePrecisionZoom));
                return float(gpg::ExpX87((current+step)*ln2,singlePrecisionZoom));
            };
            const double a=ZoomLog(distance,singlePrecisionZoom),b=ZoomLog(targetDistance,singlePrecisionZoom);
            distance=singlePrecisionZoom?zoom(float(a),float(b)):zoom(a,b);
        } else if (joyStickDead) {
            pad.blend=1;
            targetDistance=old;
        } else {
            pad.blend=old<pad.threshold ? pad.initialBlend : std::min(1.f,pad.blend+.01f);
            distance=(targetDistance-old)*pad.blend+old;
        }
        distance=std::max(controller?settings.controllerNearZoom:settings.nearZoom,
                          std::min(MaxDistance(),distance));
        // The cursor is projected through the previous frame before moving the eye.
        if (settings.zoomToCursor && (mode==0 || mode==4) && old>distance) {
            auto ray=mCamera.ScreenRay(pointer);
            ray.minimum=-infinity;
            auto hit=map.TraceSurface(ray);
            if (HasCoordinates(hit)) goal=hit+(goal-hit)*(std::max(0.f,std::min(old,distance))/old);
        }
        if (controller || !draw::defaultIndicators.freeCamera) ClampFocus();
    }
    focus=goal;
    if (controller) AdvanceReticle();
    UpdateFov();
    if (mode==3) {
        UpdateHeading(fraction);
    } else if (mode==4) {
        yaw=targetYaw;
        pitch=targetPitch;
    } else if (!lockFocus) {
        const float angle=(settings.nearPitch+ZoomFraction()*(settings.farPitch-settings.nearPitch))*radians;
        if (resetting) {
            pitch=std::clamp(angle,pitch-.1f,pitch+.1f);
            const float heading=yaw>0?pi:-pi;
            yaw=std::clamp(heading,yaw-.1f,yaw+.1f);
            if (std::fabs(yaw-heading)<.1f && std::fabs(pitch-angle)<.1f) {
                yaw=pi;
                pitch=angle;
                rotated=resetting=false;
            }
        } else if (!rotated || !settings.spinPitch) pitch=angle;
    }
    AlignFocus(map);
}

void CameraImpl::AdvanceReticle() {
    if (reticleDrift && distance<25 && pitch>=(settings.nearPitch-5)*radians) {
        const auto target=mCamera.Project(goal);
        const auto delta=goal-pad.previousGoal;
        pad.previousGoal=goal;
        if (!pad.scrolled) focus=pad.previousFocus;
        else {
            const float dx=pointer.x-target.x,dy=pointer.y-target.y;
            if (dy*dy+dx*dx>pad.driftRadiusSquared) {
                focus=focus+delta;
                pad.previousFocus=focus;
            }
            pad.scrolled=false;
        }
        pad.follow=.1f;
        return;
    }
    focus=focus+(goal-focus)*pad.follow;
    const auto d=focus-goal;
    if (d.z*d.z+d.y*d.y+d.x*d.x<=.05f) pad.follow=1;
    pad.previousFocus=focus;
    pad.previousGoal=goal;
}

bool CameraImpl::IsNISMode() const {
    auto* state=Table().State();
    return state && LuaImportedPredicate(state,"/lua/ui/game/gamemain.lua","IsNISMode");
}

bool CameraInput::Vibrating() const {
    if (!joystick) return false;
    // An uncaptured joystick recomputes its aggregated sample on every read.
    if (joystick->GetController()) {
        auto* pad=joystick->GetController();
        if (pad && pad->LeftVibrationMotorSpeed().speed) return true;
    }
    auto* pad=joystick->GetController();
    return pad && pad->RightVibrationMotorSpeed().speed;
}

void CameraImpl::RefreshView(std::optional<bool> cinematic,SharedRandom* random) {
    if (controls.fpsMode) {
        mCamera.SetFPS(aspect);
        return;
    }
    eyeRange=float(distance/std::tan(double(fov)*.5)*.5);
    const bool nis=cinematic ? *cinematic : IsNISMode();
    const float front=-std::max(eyeRange*.01f,nis?CameraMinNearClipNIS:controls.minNearClip);
    const float back=-(eyeRange+12000.f);
    const auto orientation=orthographic?draw::Orientation(pi,pi*.5f):draw::Orientation(yaw,pitch);
    const auto q=draw::Multiply(orientation,{0,0,1,0});
    const gpg::Vector3 axis{(q.x*q.z+q.y*q.w)*2,(q.y*q.z-q.x*q.w)*2,
                            1-2*(q.y*q.y+q.x*q.x)};
    if (orthographic) {
        // The frustum retains fractional extents. Only the pixel offset
        // truncates each extent to an integer.
        auto pixels=[](float value) {
            return float(value>=-2147483648.f && value<2147483648.f
                         ? int(value) : std::numeric_limits<int>::min());
        };
        const float height=distance/aspect;
        const float left=distance*-.5f,right=distance*.5f,bottom=height*-.5f,top=height*.5f;
        const gpg::Matrix4 projection{{{2.f/(right-left),0,0,0},
                                       {0,2.f/(top-bottom),0,0},
                                       {0,0,1.f/(back-front),0},
                                       {(left+right)/(left-right)-1.f/pixels(distance),
                                        (bottom+top)/(bottom-top)+1.f/pixels(height),
                                        front/(front-back),1}}};
        mCamera.Update({q,focus+axis*eyeRange},projection);
    } else {
        auto center=focus;
        if (controller && controls.snapLine && !pad.mouseMode && !lockFocus &&
            !(cinematic ? *cinematic : IsNISMode())) {
            mOther.Update({q,focus+axis*eyeRange+shake.Offset(focus,random)},
                          draw::Perspective(fov,fov,front*10,-(eyeRange+2048),aspect));
            center=SnapLine(focus,mOther);
            if (pitch<radians*30)
                center=focus+(center-focus)*(std::max(0.f,pitch)/(radians*30));
        }
        const auto eye=center+axis*eyeRange+shake.Offset(center,random);
        if (input.debug) {
            if (controls.showFocus) input.debug->Circle(center,{0,1,0},.1f,0xff00ff00,24);
            if (controls.showTarget) input.debug->Circle(goal,{0,1,0},.15f,0xffff0000,24);
        }
        mCamera.Update({q,eye},draw::Perspective(fov,fov,front,back,aspect));
    }
    if (!controller || _stricmp(Name(),"WorldCamera") || !input.cursor || !input.joystick) return;
    if (input.Vibrating() && ((input.controller && input.controller->BlocksCancel()) ||
                              input.allowFocusChange || IsDestroyed())) {
        input.joystick->KillVibrations();
        return;
    }
    const float strength=std::fabs(shake.Strength(focus));
    if (strength>=0) input.joystick->SetMotorRatios(strength,strength);
}
} // namespace Moho
