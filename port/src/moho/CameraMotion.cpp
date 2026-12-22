#include "CameraImpl.h"
#include "CameraCurve.h"
#include "OrderedFloat.h"
#include "Orientation.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Moho {
gpg::Vector3 EvaluateCameraCurve(const gpg::Matrix4& basis,float t,
                                 gpg::Vector3 a,gpg::Vector3 b,
                                 gpg::Vector3 c,gpg::Vector3 d) {
    using F=draw::detail::OrderedFloat;
    const F x(t),square=x*x,cube=square*x;
    const auto& m=basis.row;
    // The first column accumulates the quadratic and linear terms first.
    const F w0=F(m[1][0])*square+F(m[2][0])*x+F(m[0][0])*cube+F(m[3][0]);
    const auto weight=[&](int i) {
        return F(m[0][i])*cube+F(m[1][i])*square+F(m[2][i])*x+F(m[3][i]);
    };
    const F w1=weight(1),w2=weight(2),w3=weight(3);
    gpg::Vector3 result;
    for (int i=0;i<3;++i)
        result[i]=F(a[i])*w0+F(b[i])*w1+F(c[i])*w2+F(d[i])*w3;
    return result;
}

namespace {
constexpr float pi=3.1415927410125732f;
constexpr float radians=.01745329238474369f;

// The scalar and vector forms accumulate their four terms in different orders.
struct Hermite {
    float from,to,out,in,pitchOut;
    explicit Hermite(float t) {
        const float t2=t*t,t3=t2*t;
        const auto& m=CameraHermiteBasis.row;
        from=m[0][0]*t3+m[1][0]*t2+m[2][0]*t+m[3][0];
        to=m[1][1]*t2+m[0][1]*t3+m[2][1]*t;
        out=t3+m[1][2]*t2+t;
        // Pitch evaluates the linear term first at 0x9bf5e6. Rounding
        // differs when the angular transition has its own duration.
        pitchOut=t+m[1][2]*t2+t3;
        in=t3-t2+m[2][3]*t;
    }
    float Scalar(float a,float b,float startSlope,float endSlope) const {
        return a*from+endSlope*in+startSlope*out+b*to;
    }
    gpg::Vector3 Point(gpg::Vector3 a,gpg::Vector3 b,gpg::Vector3 startSlope,gpg::Vector3 endSlope) const {
        return a*from+b*to+startSlope*out+endSlope*in;
    }
};

float Ease(float t,int easing) {
    if (easing==1) return float(std::sin(double(t)*(.5f*pi)));
    if (easing==2) {
        if (t<.5f) return float((1-std::cos(double(t)*pi))*.5);
        return float(.5+std::sin((double(t)-.5)*pi)*.5);
    }
    return t;
}
} // namespace

draw::Pose CameraImpl::SubjectPose(const UserEntity& entity,float fraction,int bone) const {
    return tracking.pose ? tracking.pose(entity,fraction,bone) : draw::Pose{{1,0,0,0},entity.mPosition};
}

void CameraImpl::AdvanceTarget(float fraction,float elapsed) {
    if (tracking.waiting) {
        tracking.delay=std::max(0.f,tracking.delay-elapsed);
        if (tracking.delay==0) NextEntity();
    }
    if (mode==4) {
        targetYaw+=tracking.turnsPerSecond*elapsed*(2*pi);
        targetDistance+=tracking.distancePerSecond*elapsed;
        return;
    }
    if (mode!=2 && mode!=3) return;
    if (const auto* target=TrackedEntity()) {
        const auto pose=SubjectPose(*target,fraction,tracking.bone);
        goal=pose.position;
        if (mode==3) {
            // The bone-less path interpolates the point but leaves the
            // separate orientation temporary at identity.
            const auto r=tracking.bone==-1 ? draw::Rotation{1,0,0,0} : pose.rotation;
            FaceSubject(r);
        }
    } else {
        tracking.waiting=true;
        if (mode==2 && tracking.subjects.size()<=1) NotifyTracking(false);
        mode=0;
        if (rotated) resetting=true;
    }
    if (controller && !pad.mouseMode && tracking.setCursor && !_stricmp(tracking.name.c_str(),"WorldCamera"))
        tracking.setCursor(goal);
}

void CameraImpl::AdvanceTransition(float fraction) {
    const float phase=float((MotionTime()-tracking.startTime)/tracking.duration);
    if (!controller && mode==2) {
        if (auto* target=TrackedEntity()) goal=SubjectPose(*target,fraction,-1).position;
    }
    if (phase>=1) {
        focus=goal;
        tracking.duration=0;
        distance=targetDistance;
        if (mode!=5) tracking.complete.Set(true);
        if (mode==4 || mode==3) {
            rotated=true;
            yaw=targetYaw;
            pitch=targetPitch;
        }
    } else {
        float t=phase;
        if (!controller) {
            if (mode==3) t=tracking.rotationDuration>0
                ? std::min(1.f,float((MotionTime()-tracking.startTime)/tracking.rotationDuration)) : 1.f;
            t=Ease(t,tracking.easing);
        }
        const Hermite curve(t);
        const auto& a=tracking.start;
        const auto& out=tracking.outgoing;
        const auto& in=tracking.incoming;
        if (mode==4 || mode==3) {
            pitch=a.pitch*curve.from+in.pitch*curve.in+out.pitch*curve.pitchOut+
                targetPitch*curve.to;
            yaw=curve.Scalar(a.yaw,targetYaw,out.yaw,in.yaw);
            rotated=true;
        }
        distance=curve.Scalar(a.distance,targetDistance,out.distance,in.distance);
        focus=curve.Point(a.focus,goal,out.focus,in.focus);
        if (lockFov) fov=curve.Scalar(a.fov,tracking.targetFov,out.fov,in.fov);
    }
    if (mode!=4 && mode!=3 && mode!=2)
        pitch=(settings.nearPitch+ZoomFraction()*(settings.farPitch-settings.nearPitch))*radians;
    UpdateFov();
    if (tracking.terrain) AlignFocus(*tracking.terrain);
    if (phase>=1 && mode!=3 && mode!=2 && !lockFocus) mode=0;
}
} // namespace Moho
