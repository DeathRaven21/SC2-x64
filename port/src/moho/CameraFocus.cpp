#include "CameraImpl.h"
#include "AimMath.h"
#include "Orientation.h"
#include "DrawBox.h"
#include <algorithm>
#include <cmath>

namespace Moho {
namespace {
float NearHeading(float start,float heading) {                                // 0x9bd9f0
    constexpr float pi=3.1415927410125732f;
    float angle=draw::WrapAngle(heading);
    if (std::fabs(angle-start)>pi) angle+=angle<start ? 2*pi : -2*pi;
    return angle;
}

float SubjectYaw(draw::Rotation r) {
    const float y=2*(r.z*r.x+r.y*r.w),x=1-2*(r.y*r.y+r.x*r.x);
    return float(draw::Atan2(y,x));
}
} // namespace

void CameraImpl::FaceSubject(draw::Rotation r) {
    targetPitch=float(draw::Pitch(r)+tracking.pitchOffset);
    targetYaw=NearHeading(tracking.start.yaw,SubjectYaw(r));
}

void CameraImpl::UpdateHeading(float fraction) {
    if (const auto* entity=TrackedEntity()) {
        const auto r=SubjectPose(*entity,fraction,-1).rotation;
        yaw=SubjectYaw(r);
        pitch=float(draw::Pitch(r)+tracking.pitchOffset);
    }
}

void CameraImpl::NotifyTracking(bool value) {
    tracking.changes.Notify({tracking.name,value});
}

void CameraImpl::StopTracking() {
    if (mode==2) NotifyTracking(false);
    mode=0;
    tracking.delay=0;
    tracking.waiting=false;
}

void CameraImpl::SetOrbitRates(float turns,float speed) {
    tracking.turnsPerSecond=turns;
    tracking.distancePerSecond=speed;
    rotated=true;
    mode=4;
}

void CameraImpl::BeginMotion(float seconds,float rotationSeconds) {
    tracking.start={};
    tracking.startTime=0;
    tracking.duration=seconds;
    tracking.rotationDuration=rotationSeconds;
    if (seconds>0) {
        tracking.startTime=tracking.clock ? tracking.clock() : tracking.elapsed;
        tracking.start={focus,distance,pitch,draw::WrapAngle(yaw),tracking.targetFov};
        tracking.complete.Set(false);
    }
}

void CameraImpl::InitTangents() {
    if (tracking.customTangents) return;
    const auto& begin=tracking.start;
    tracking.incoming=tracking.outgoing={goal-begin.focus,targetDistance-begin.distance,
        targetPitch-begin.pitch,targetYaw-begin.yaw,tracking.targetFov-begin.fov};
}

void CameraImpl::SnapFocus(bool clamp) {
    distance=targetDistance;
    if (clamp) ClampFocus();
    focus=goal;
    if (tracking.terrain) AlignFocus(*tracking.terrain);
    goal=focus;
    UpdateFov();
}

void CameraImpl::FocusPosition(gpg::Vector3 point,float seconds) {
    if (mode==2) NotifyTracking(false);
    BeginMotion(seconds);
    goal=point;
    mode=0;
    if (seconds==0) SnapFocus(true);
    else InitTangents();
}

void CameraImpl::FocusBounds(const gpg::AxisAlignedBox& box,float seconds) {
    if (mode==2) NotifyTracking(false);
    BeginMotion(seconds);
    tracking.box=box;
    goal=box.Center();
    targetDistance=std::max(box.high.x-box.low.x,box.high.z-box.low.z);
    mode=1;
    if (seconds==0) SnapFocus(true);
    if (controller && tracking.setCursor) tracking.setCursor(goal);
    if (seconds!=0) InitTangents();
}

void CameraImpl::FocusEntity(UserEntity* entity,float seconds) {
    draw::Box3f visual;
    auto* unit=dynamic_cast<UserUnit*>(entity);
    if (!unit || !tracking.bounds || !tracking.bounds(*unit,visual)) visual=draw::InvalidBox();
    auto box=draw::Enclose(visual);
    for (int axis:{0,2}) {
        box.low[axis]-=tracking.entityBoxExpand;
        box.high[axis]+=tracking.entityBoxExpand;
    }
    FocusBounds(box,seconds);
    if (seconds==0) StopTracking();
}

bool CameraImpl::SetSubjects(const UserSelection& selection) {
    auto& units=tracking.subjects;
    tracking.delay=0;
    tracking.waiting=false;
    units.clear();
    units.reserve(selection.size());
    for (const auto& entry:selection) if (auto* entity=entry.second.Get()) units.emplace_back(entity);
    tracking.current=0;
    return !units.empty();
}

void CameraImpl::FollowSelection(const UserSelection& selection,float offset,float range,
                                 float seconds,float turnSeconds,int bone) {
    if (mode==2) NotifyTracking(false);
    if (!SetSubjects(selection)) return;
    BeginMotion(seconds,turnSeconds);
    const auto& entity=*tracking.subjects.front().Get();
    tracking.bone=bone;
    tracking.pitchOffset=offset;
    // The first heading always comes from the logical entity, even when
    // the starting position and later timed frames use a visual bone.
    goal=bone==-1 ? entity.mPosition : SubjectPose(entity,1,bone).position;
    FaceSubject(SubjectPose(entity,1,-1).rotation);
    targetDistance=range;
    mode=3;
    if (seconds==0) {
        yaw=targetYaw;
        pitch=targetPitch;
        SnapFocus(false);
    } else InitTangents();
}

void CameraImpl::FocusSelection(const UserSelection& selection,bool track,float range,float seconds) {
    if (!SetSubjects(selection)) return;
    BeginMotion(seconds);
    goal=tracking.subjects.front().Get()->mPosition;
    targetDistance=range;
    if (track) {
        mode=2;
        NotifyTracking(true);
    } else {
        if (mode==2) NotifyTracking(false);
        mode=0;
    }
    InitTangents();
}

UserEntity* CameraImpl::TrackedEntity() const {
    if ((mode!=2 && mode!=3) || tracking.current>=tracking.subjects.size()) return nullptr;
    return tracking.subjects[tracking.current].Get();
}

void CameraImpl::NextEntity() {
    auto& units=tracking.subjects;
    while (!units.empty()) {
        // After an expired link is erased the original loop advances again
        // from the successor. A cursor at the end wraps to the first item.
        if (++tracking.current>=units.size()) tracking.current=0;
        if (units[tracking.current].Get()) {
            mode=2;
            tracking.delay=0;
            tracking.waiting=false;
            NotifyTracking(true);
            return;
        }
        NotifyTracking(false);
        units.erase(units.begin()+tracking.current);
    }
}

void CameraImpl::MoveTo(gpg::Vector3 point,float heading,float tilt,float range,float lens,float seconds) {
    if (mode==2) NotifyTracking(false);
    BeginMotion(seconds);
    targetPitch=tilt;
    targetYaw=NearHeading(tracking.start.yaw,heading);
    targetDistance=range;
    goal=point;
    tracking.targetFov=lens;
    if (seconds==0) {
        mode=0;
        yaw=targetYaw;
        pitch=targetPitch;
        rotated=true;
        fov=lens;
        SnapFocus(false);
    } else {
        mode=4;
        InitTangents();
    }
}

void CameraImpl::MoveToFov(float value,float seconds) {
    MoveTo(goal,yaw,pitch,targetDistance,value,seconds);
}

void CameraImpl::MoveToDistance(float value,float seconds) {
    MoveTo(goal,yaw,pitch,value,tracking.targetFov,seconds);
}
} // namespace Moho
