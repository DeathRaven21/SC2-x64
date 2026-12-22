#include "CameraConsole.h"
#include "CameraList.h"
#include "MatrixOps.h"
#include "gpg/Decimal.h"
#include "gpg/Log.h"
#include <type_traits>

namespace Moho::draw {
CameraCommands::CameraCommands(Console& console) : CameraCommands(console,CameraList::Get()) {}

CameraCommands::CameraCommands(Console& console,CameraList& list) {
    auto& d=list.Defaults();
    auto global=[&](const char* name,const char* help,float& value) {
        commands.push_back(std::make_unique<TConVar<float>>(console,name,help,value));
    };
    auto bind=[&](const char* name,const char* help,auto& value,auto write) {
        using T=std::remove_reference_t<decltype(value)>;
        auto execute=[name,&list,&value,write](const ConsoleArgs& args) {
            TConVar<T>::ApplyArgs(name,value,args);
            for (auto* view:list.Cameras()) write(*view,value);
        };
        commands.push_back(std::make_unique<CConFunc>(console,name,help,execute));
    };
    auto setting=[&](const char* name,const char* help,auto field) {
        bind(name,help,d.settings.*field,[field](CameraImpl& view,auto value){ view.settings.*field=value; });
    };
    auto control=[&](const char* name,const char* help,auto field) {
        bind(name,help,d.*field,[field](CameraImpl& view,auto value){ view.controls.*field=value; });
    };
    // 0x1064620, 0x10874e0..0x1087e20 in registration order.
    global("cam_DefaultLOD","default value for camera level-of-detail scaling factor",Camera::defaultLOD);
    setting("cam_NearZoom","Closest mouse can zoom in to terrain",&CameraSettings::nearZoom);
    setting("cam_FarZoom","Farthest mouse can zoom in to terrain",&CameraSettings::farZoom);
    setting("cam_NearFOV","FOV to use for perspective camera at nearest zoom, in degrees",&CameraSettings::nearFov);
    setting("cam_FarFOV","FOV to use for perspective camera at farthest zoom, in degrees",&CameraSettings::farFov);
    setting("cam_NearPitch","Pitch of camera at nearest zoom, in degrees",&CameraSettings::nearPitch);
    setting("cam_FarPitch","Pitch of camera at farthest zoom, in degrees",&CameraSettings::farPitch);
    setting("cam_ZoomAmount","How far to zoom in response to the mouse wheel.",&CameraSettings::zoomAmount);
    setting("cam_ZoomSpeedSmall","How fast the camera actually moves in response to a small zoom.",&CameraSettings::minimumRate);
    setting("cam_ZoomSpeedLarge","How fast the camera actually moves in response to a large zoom.",&CameraSettings::zoomRate);
    control("cam_TrackProjectileTimeout","Delay after tracking a projectile.",&CameraControls::projectileTimeout);
    setting("cam_SpinSpeed","How fast mouse spins camera, in degrees across screen size",&CameraSettings::spinSpeed);
    control("cam_PanSpeed","How fast the camera pans.",&CameraControls::panSpeed);
    control("cam_KeyPanSpeed","How fast the camera pans when activated from the keyboard.",&CameraControls::keyPanSpeed);
    control("cam_JoyPanSpeed","How fast the camera pans when activated from the joystick.",&CameraControls::joyPanSpeed);
    bind("cam_ShakeMult","How much camera shake to allow.",d.shakeScale,[](CameraImpl& view,float value){ view.shake.scale=value; });
    bind("cam_EntityBoxExpand","How much to expand the entity box when targetting entity",d.entityBoxExpand,[](CameraImpl& view,float value){ view.tracking.entityBoxExpand=value; });
    setting("cam_MinSpinPitch","The min pitch resulting from a spin",&CameraSettings::minPitch);
    setting("cam_MaxZoomMult","Extra zoom out buffer so we can see the borders of the map clearly",&CameraSettings::extraWidth);
    control("cam_ZoomSlowDown","CT zoom trick",&CameraControls::zoomSlowDown);
    setting("cam_SpinWithPitch","Camera spin includes pitch modification",&CameraSettings::spinPitch);
    setting("cam_ZoomToCursor","Camera zooms to cursor",&CameraSettings::zoomToCursor);
    global("cam_FPSFOV","FOV to use for FPS camera mode, in degrees",Camera::fpsFov);
    control("cam_FPSMode","Force camera into FPS mode",&CameraControls::fpsMode);
    control("cam_FixedDistToCollisionMesh","If true: camera maintains constant distance from mesh rising and dropping with it. If false: camera will rise if necessary but not drop back down",&CameraControls::fixedDistance);
    setting("joy_cameraNearZoom","Closest mouse can zoom in to terrain on 360",&CameraSettings::controllerNearZoom);
    control("joy_cameraZoomSpeed","How fast to zoom in response to the mouse wheel.",&CameraControls::joyZoomSpeed);
    control("joy_cameraNearPanRate","Joystick Camera Pan Rate when zoomed-in",&CameraControls::joyNearPan);
    control("joy_cameraMidPanRate","Joystick Camera Pan Rate when mid-zoomed",&CameraControls::joyMidPan);
    control("joy_cameraFarPanRate","Joystick Camera Pan Rate when zoomed-out",&CameraControls::joyFarPan);
    bind("joy_reticleDetatchDistance","Joystick Reticle disconnects from screen-center, as reticle approaches map edge",d.joyDetach,[](CameraImpl& view,float value){
        view.controls.joyDetach=view.settings.clampFactor=value;
    });
    setting("joy_doClampAdjust","Use the clipping clamp thingy",&CameraSettings::adjustClamp);
    control("joy_SnapLine","Use the new snap position",&CameraControls::snapLine);
    control("joy_ShowCameraStats","Show/draw camera target info",&CameraControls::showStats);
    control("joy_PanAccelerateMultiplier","How much faster the camera pans when accelerated",&CameraControls::joyAcceleration);
    control("dbg_ShowCameraFocusPos","Show/draw camera target info",&CameraControls::showFocus);
    control("dbg_ShowCameraTargetPos","Show/draw camera target info",&CameraControls::showTarget);
    control("cam_MinNearClip","Set the camera minimum near clip value",&CameraControls::minNearClip);
    global("cam_MinNearClipNIS","Set the camera minimum near clip value for the NIS",CameraMinNearClipNIS);

    auto action=[&](const char* name,const char* help,CConFunc::Callback callback) {
        commands.push_back(std::make_unique<CConFunc>(console,name,help,std::move(callback)));
    };
    action("UI_ResetView","Reset a named camera to the default view",           // 0x9c5620
           [&list](const ConsoleArgs& args) {
        for (std::size_t i=1;i<args.size();++i) {
            auto* c=list.Find(args[i].c_str());
            if (c && c->tracking.terrain) c->ResetWorld(*c->tracking.terrain);
        }
    });
    action("cam_SetLOD","Set the lod scale factor for a camera",               // 0x9c5690
           [&list](const ConsoleArgs& args) {
        if (args.size()<3) return;
        if (auto* c=list.Find(args[1].c_str())) c->SetLOD(float(gpg::STR_Atof(args[2].c_str())));
    });
    action("DumpCamera","Dump out camera position data for the editor",         // 0x9c5710
           [&list](const ConsoleArgs&) {
        if (auto* c=list.Find("WorldCamera")) {
            gpg::LOG_Printf("Camera:");
            gpg::LOG_Printf("  TargetPos: %s",Format(c->Target()).c_str());
            gpg::LOG_Printf("  Orientation: %f, %f, 0.0",c->Yaw(),c->Pitch());
            gpg::LOG_Printf("  Zoom: %f",c->Distance());
        }
    });
    action("ReloadCameraDefaults","Reload Camera defaults from CameraDefaults.lua",
           [&list](const ConsoleArgs&) {                                      // 0x9c5810
        auto* c=list.Find("WorldCamera");
        if (!c || !c->tracking.terrain) return;
        if (auto* L=c->Table().State()) list.Defaults().ResetWorldCamera(L,list,*c->tracking.terrain);
    });
}
} // namespace Moho::draw