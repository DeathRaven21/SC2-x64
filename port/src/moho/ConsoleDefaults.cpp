#include "ConsoleStats.h"
#include "AiReconDB.h"
#include "CameraConsole.h"
#include "CameraList.h"
#include "AnimConsole.h"
#include "D3DDeviceConsole.h"
#include "D3DTextureConsole.h"
#include "ConsoleVariables.h"
#include "Joystick.h"
#include "MauiInputSettings.h"
#include "ClientConsole.h"
#include "SimDriverConsole.h"
#include "SelectionConsole.h"
#include "UIConsole.h"
#include "UIKeyMap.h"
#include "UserLuaConsole.h"
#include "UserDebugConsole.h"
#include "UserSpawnConsole.h"
#include "UserOrderConsole.h"
#include "SelectionBox.h"
#include "CommandFeedback.h"
#include "StrategicSettings.h"
#include "StrategicIconConsole.h"
#include "LifeBarConsole.h"
#include "IndicatorConsole.h"
#include "ProjectileConsole.h"
#include "MeshConsole.h"
#include "FrameDumpConsole.h"
#include "SceneConsole.h"
#include "UserWorldInput.h"
#include "LogConsole.h"
#include "NavigationConsole.h"
#include "GpNavConsole.h"
#include "MapProps.h"
#include "ParticleCommands.h"
#include "PerforceConsole.h"
#include "ResourceConsole.h"
#include "SoundConsole.h"
#include "UserSoundConsole.h"
#include "SimConsoleCommands.h"
#include "EmitterConsole.h"
#include "LuaDoc.h"
#include "LuaUtility.h"

namespace Moho {

namespace {
auto& GetDefaults() {
    // Registered commands unregister by name in their destructors.
    // Construct the registry first so it survives all of them.
    struct Defaults {
        Console registry;
        ConsoleCommands commands{registry};
        TestConsoleVariables variables{registry};
        TConVar<bool> joystickInput{registry,"joy_useJoystickInput",
            "Use Joystick Input (true/false)",Joystick::Get().useJoystickInput};   // 0x1086a10
        TConVar<bool> joystickIdle{registry,"dbg_disableJoystickIdleBeats",
            "Disable joystick idle events for debugging purposes? (true/false)",Joystick::Get().idleSuppressed};
        TConVar<float> joystickDoubleClick{registry,"joy_doubleclickwindow",
            "Joystick Double Click Detection Window",Joystick::Get().doubleClickMs};
        TConVar<float> joystickHold{registry,"joy_heldbuttonwindow",
            "Joystick Held Button Detection Window",Joystick::Get().holdMs};
        TConVar<bool> disableMouse{registry,"con_disableMouseEvents",
            "Disable All Mouse Events? (true/false)",MauiInputSettings::disableMouseEvents}; // 0x10873a0
        TConVar<bool> appendQueue{registry,"ui_AutoAppendMode",
            "If false, modifier key will cancel the build queue rather than append.",MauiInputSettings::autoAppendMode}; // 0x10873e0
        ClientConsole clients{registry};
        SimDriverConsole driver{registry};
        SimConsoleCommands simCommands{registry};
        UIConsole userInterface{registry,simCommands.context};
        UIKeyMap keyMap{registry};
        SelectionConsole groups{registry,simCommands.context};
        UserDebugConsole debugUI{registry,simCommands.context};
        UserOrderConsole userOrders{registry,simCommands.context};
        EmitterConsole emitters{registry,simCommands.context};
        draw::StrategicIconConsole icons{registry};
        draw::LifeBarConsole bars{registry};
        draw::ProjectileConsole projectiles{registry};
        draw::IndicatorConsole indicators{registry};
        draw::MeshConsole meshes{registry};
        draw::FrameDumpConsole frameDump{registry,simCommands.context};
        draw::SceneConsole scene{registry};
        CameraList cameras;
        UserSpawnConsole spawn{registry,simCommands.context,cameras};
        CameraTrackingConsole tracking{registry,simCommands.context,cameras};
        bool debugBeam=false;
        TConVar<bool> collisionBeam{registry,"dbg_CollisionBeam",
            "Draw collision beam debug stuff.",debugBeam};                        // 0x1077d30
        TConVar<bool> debugAltClick{registry,"ui_DebugAltClick",
            "Enable ALT+Click debug command to switch armies",WorldSelection::DebugAltClick}; // 0x1091a70
        TConVar<unsigned> dragColor{registry,"ui_DragSelectColor",
            "Color of the inside of the drag select box",DragSelectColor};      // 0x1091ad0
        TConVar<std::string> feedback{registry,"ren_CommandFeedbackTechnique",
            "Default render technique for command feedback decal",CommandFeedbackTechnique}; // 0x108b740
        TConVar<int> stretchCursorClumpRange{registry,"ui_StretchCursorClumpRange",
            "Stretch cursor range when in strategic view.",StrategicSettings::stretchCursorClumpRange}; // 0x1091710
        TConVar<float> zoomLowerBound{registry,"ui_ZoomLowerBound",
            "Camera must be zoomed in more than this to allow spinning",StrategicSettings::zoomLowerBound}; // 0x1092580
        TConVar<bool> viewClumping{registry,"ui_ViewClumping",
            "Turn on clumping icons on strategic view",StrategicSettings::viewClumping}; // 0x1091c80
        TConVar<float> selectedAlpha{registry,"ui_ClumpSelectedAlpha",
            "Alpha value when clump is selected",StrategicSettings::selectedAlpha}; // 0x1091cb0
        TConVar<float> unselectedAlpha{registry,"ui_ClumpUnselectedAlpha",
            "Alpha value when clump is unselected",StrategicSettings::unselectedAlpha}; // 0x1091ce0
        TConVar<bool> alwaysVisible{registry,"ui_ClumpAlwaysVisible",
            "Always show clumps, even when selected",StrategicSettings::alwaysVisible}; // 0x1091d10
        TConVar<int> minUnits{registry,"ui_ClumpMinNumUnits",
            "Only clump if we have at least this many units",StrategicSettings::minUnits}; // 0x1091d40
        TConVar<bool> scaleToNumUnits{registry,"ui_ClumpScaleToNumUnits",
            "Scale clump size to number of units in clump",StrategicSettings::scaleToNumUnits}; // 0x1091d70
        TConVar<float> scaleSmall{registry,"ui_ClumpScaleSmall",
            "Clump scale when a small number of units are selected",StrategicSettings::scaleSmall}; // 0x1091da0
        TConVar<float> scaleLarge{registry,"ui_ClumpScaleLarge",
            "Clump scale when a large number of units are selected",StrategicSettings::scaleLarge}; // 0x1091dd0
        TConVar<int> smallUnits{registry,"ui_ClumpScaleSmallNumUnits",
            "Clump considers less than this number of units small",StrategicSettings::smallUnits}; // 0x1091e00
        TConVar<int> largeUnits{registry,"ui_ClumpScaleLargeNumUnits",
            "Clump considers more than this number of units large",StrategicSettings::largeUnits}; // 0x1091e30
        TConVar<bool> freezeOnHover{registry,"ui_ClumpFreezeWhenMouseover",
            "Freeze position of clump when mouse over clump",StrategicSettings::freezeOnHover}; // 0x1091e60
        TConVar<bool> selectAnything{registry,"UI_SelectAnything",
            "Debug to allow UI to select anything",WorldSelection::SelectAnything}; // 0x1091b20
        TConVar<int> recon{registry,"recon_debug","Show debug recon info for specified army index",
                           CAiReconDBImpl::sDebugArmy};                       // 0x106f130, 0x10a6790
        TConVar<int> propDensity{registry,"WLD_IgnorePropsWhenLoading",
            "When a map loads, what percentage of props should be ignored? (dropped from the map): 0=none, 1=1/4, 2=1/2, 3=3/4, 4=all",
            WLD_IgnorePropsWhenLoading};                                       // 0x108d500, 0x10be1c0
        ConsoleStats statistics{registry,EngineStats::Get()};
        D3DDeviceCommands d3d{registry};
        D3DTextureCommands textures{registry};
        draw::CameraCommands camera{registry,cameras};
        AnimCommands animation{registry};
        LogCommands logs{registry};
        NavigationDebugCommands navigation{registry};
        GpNavConsole gpnav{registry,simCommands.context,navigation,cameras};
        ParticleCommands particles{registry};
        ResourceCommands resources{registry};
        SoundCommands sounds{registry};
        UserSoundConsole userSounds{registry};
        UserLuaConsole lua{registry};
        LuaDocCommand luaDoc{registry};
        VersionCommand version{registry};
        PerforceCommands perforce{registry};
    };
    static Defaults defaults;
    return defaults;
}
} // namespace

Console& Console::Get() { return GetDefaults().registry; }
UIKeyMap& UIKeyMap::Get() { return GetDefaults().keyMap; }
UIConsole& UIConsole::Get() { return GetDefaults().userInterface; }
UserSpawnConsole& UserSpawnConsole::Get() { return GetDefaults().spawn; }
CameraList& CameraList::Get() { return GetDefaults().cameras; }
GpNavConsole& GpNavConsole::Get() { return GetDefaults().gpnav; }
NavigationDebugCommands& NavigationDebugCommands::Get() { return GetDefaults().navigation; }
EmitterConsole& EmitterConsole::Get() { return GetDefaults().emitters; }
SimConsoleCommands& SimConsoleCommands::Get() { return GetDefaults().simCommands; }

} // namespace Moho
