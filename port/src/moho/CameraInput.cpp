#include "CameraImpl.h"
#include "DrawMath.h"
#include "UserWorldView.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Moho {
namespace {
int Pixel(float value) {
    return value>=-2147483648.f && value<2147483648.f ? int(value) : std::numeric_limits<int>::min();
}
} // namespace

void CameraImpl::Scroll(draw::Point2 delta,bool keyboard) {
    if (IsNISMode()) return;
    StopTracking();
    const auto& basis=mCamera.inverseView.row;
    const gpg::Vector3 side{basis[0][0],basis[0][1],basis[0][2]};
    gpg::Vector3 forward{basis[1][0],0,basis[1][2]};
    draw::Normalize(forward);
    const float inverse=1.f/mCamera.size.x;
    if (controller) {
        const float nearRate=controls.joyPanSpeed*controls.joyNearPan;
        const float midRate=controls.joyPanSpeed*controls.joyMidPan;
        const float farRate=controls.joyPanSpeed*controls.joyFarPan;
        const float farDistance=MaxDistance(),middle=farDistance*.5f;
        const bool near=distance<middle;
        const float low=float(std::log(double(near?settings.controllerNearZoom:middle)));
        const float high=float(std::log(double(near?middle:farDistance)));
        const float current=float(std::log(double(distance)));
        const float t=(std::max(low,std::min(high,current))-low)/(high-low);
        const float start=near?nearRate:midRate,end=near?midRate:farRate;
        const float speed=(t*(end-start)+start)*strength;
        goal=goal-side*(inverse*distance*delta.x*speed);
        goal=goal+forward*(inverse*delta.y*speed*distance);
        goal.x=std::max(float(playable.x0),std::min(float(playable.x1),goal.x));
        goal.z=std::max(float(playable.y0),std::min(float(playable.y1),goal.z));
        if (input.cursor && input.movePointer) {
            WorldCursor cursor=*input.cursor;
            input.movePointer(Pixel(cursor.feedback.x),Pixel(cursor.feedback.y));
        }
    } else {
        const float rate=keyboard?controls.keyPanSpeed:controls.panSpeed;
        goal=goal-side*(strength*rate*inverse*delta.x*distance);
        goal=goal+forward*(strength*rate*delta.y*inverse*distance);
    }
    pad.scrolled=true;
}
} // namespace Moho