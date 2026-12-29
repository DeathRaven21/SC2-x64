#include "CameraStartup.h"
#include "STIMap.h"
#include <algorithm>

namespace Moho {
namespace {
constexpr float radians=.01745329238474369f;
constexpr float pi=3.1415927410125732f;
} // namespace

void CameraImpl::ResetWorld(const STIMap& map) {                               // 0x9bce90
    mapWidth=map.Width();
    mapHeight=map.Height();
    playable=map.PlayableArea();
    tracking.terrain=&map;
    fov=settings.farFov*radians;
    targetYaw=yaw=pi;
    rotated=false;
    targetPitch=pitch=settings.farPitch*radians;
    tracking.pitchOffset=0;
    tracking.customTangents=true;
    goal.x=float(mapWidth)*.5f;
    goal.z=float(mapHeight)*.5f;
    goal.y=map.SurfaceHeight(goal.x,goal.z);
    targetDistance=MaxDistance();
    lastWheel=1;
    if (controller && tracking.setCursor) tracking.setCursor(goal);
    tracking.turnsPerSecond=tracking.distancePerSecond=0;
    StopTracking();
    focus=goal;
    AlignFocus(map);
    distance=targetDistance;
    joyStickDead=reticleDrift=false;
    pad.previousFocus=focus;
    pad.previousGoal=goal;
    pad.scrolled=pad.mouseMode=false;
    pad.driftRadiusSquared=62500;
    pad.blend=1;
    pad.threshold=300;
    pad.initialBlend=.1f;
}

void ConfigureWorldCamera(CameraImpl& camera,const STIMap& map,draw::Point2 origin,
                          draw::Point2 size,const gpg::Vector3* point,float range) {
    // The supplied CameraDefaults.lua overrides the engine's near and far
    // pitch on the regular player view. The mini-map has its own setup.
    camera.settings=CameraSettings{};
    camera.singlePrecisionZoom=false;
    camera.settings.nearPitch=30;
    camera.settings.farPitch=70;
    FocusWorldCamera(camera,map,origin,size,point,range);
}

void FocusWorldCamera(CameraImpl& camera,const STIMap& map,draw::Point2 origin,draw::Point2 size,
                      const gpg::Vector3* point,float range) {
    camera.tracking.name="WorldCamera";
    camera.SetExpanded(true);
    camera.SetViewport(origin,size);
    camera.ResetWorld(map);
    if (range>0 || point) {
        // End state of the user camera's timed zoom (0x9bf350). The
        // unadjusted goal survives the terrain correction to the focus.
        if (range>0) camera.targetDistance=camera.distance=range;
        if (point) camera.goal=*point;
        camera.focus=camera.goal;
        camera.pitch=(camera.settings.nearPitch+camera.ZoomFraction()*
                     (camera.settings.farPitch-camera.settings.nearPitch))*radians;
        camera.UpdateFov();
        camera.AlignFocus(map);
    }
    camera.RefreshView();
}

void ConfigureCampaignCamera(CameraImpl& camera,const STIMap& map,draw::Point2 origin,draw::Point2 size,
                             float widthScale) {
    // Before loading the new camera script, the original frames the full map
    // at aspect one with the process's current MaxZoomMult. A mission can
    // change it for subsequent starts. The displayed pitch uses client aspect.
    const float zoom=std::max(widthScale*map.Width()*widthScale,float(map.Height()));
    ConfigureWorldCamera(camera,map,origin,size,nullptr,zoom);
    camera.singlePrecisionZoom=true;
}
} // namespace Moho
