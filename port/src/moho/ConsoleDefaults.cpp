#include "ConsoleStats.h"
#include "AiReconDB.h"
#include "CameraConsole.h"
#include "CameraList.h"
#include "AnimConsole.h"
#include "D3DDeviceConsole.h"
#include "D3DTextureConsole.h"
#include "ConsoleVariables.h"
#include "Joystick.h"
#include "UISceneTicks.h"
#include "UISceneConsole.h"
#include "ObjectiveTiming.h"
#include "HudTooltipSettings.h"
#include "MauiInputSettings.h"
#include "ClientConsole.h"
#include "SimDriverConsole.h"
#include "SelectionConsole.h"
#include "UIConsole.h"
#include "Voice.h"
#include "UIKeyMap.h"
#include "UserLuaConsole.h"
#include "UserDebugConsole.h"
#include "UserSpawnConsole.h"
#include "UserOrderConsole.h"
#include "SelectionBox.h"
#include "CommandFeedback.h"
#include "EconomyOverlaySettings.h"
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
#include "UserFog.h"
#include "UserFrameTiming.h"
#include "WldSessionConsole.h"
#include "UserWorldSettings.h"
#include "WorldViewSettings.h"
#include "CampaignState.h"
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
        TConVar<float> joystickAnalogRepeat{registry,"joy_uiAnalogRepeatRate",
            "Joystick analog repeat rate",ui::SceneTicks::analogRepeatRate};   // 0x108ee10
        ui::SceneCommands sceneCommands{registry};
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
        TConVar<bool> econHide{registry,"ui_econ_Hide",
            "Hide economy UI",draw::EconomyOverlaySettings::hide}; // 0x108b7f0
        TConVar<bool> econFloating{registry,"ui_econ_fltText",
            "Turn on economy float text",draw::EconomyOverlaySettings::floating}; // 0x108b830
        TConVar<int> econPoint{registry,"ui_econ_fltText_point",
            "Economy float text font point",draw::EconomyOverlaySettings::point}; // 0x108b870
        TConVar<float> econDuration{registry,"ui_econ_fltText_dur",
            "Economy float text duration",draw::EconomyOverlaySettings::duration}; // 0x108b8b0
        TConVar<float> econVelocity{registry,"ui_econ_fltText_vel",
            "Economy float text raise velocity",draw::EconomyOverlaySettings::velocity}; // 0x108b8f0
        TConVar<float> econMassX{registry,"ui_econ_fltText_offsetX_Mass",
            "Economy float text mass offset on the world X",draw::EconomyOverlaySettings::mass.x}; // 0x108b930
        TConVar<float> econMassY{registry,"ui_econ_fltText_offsetY_Mass",
            "Economy float text mass offset on the world Y",draw::EconomyOverlaySettings::mass.y}; // 0x108b970
        TConVar<float> econMassZ{registry,"ui_econ_fltText_offsetZ_Mass",
            "Economy float text mass offset on the world Z",draw::EconomyOverlaySettings::mass.z}; // 0x108b9b0
        TConVar<float> econEnergyX{registry,"ui_econ_fltText_offsetX_Ener",
            "Economy float text economy offset on the world X",draw::EconomyOverlaySettings::energy.x}; // 0x108b9f0
        TConVar<float> econEnergyY{registry,"ui_econ_fltText_offsetY_Ener",
            "Economy float text economy offset on the world Y",draw::EconomyOverlaySettings::energy.y}; // 0x108ba30
        TConVar<float> econEnergyZ{registry,"ui_econ_fltText_offsetZ_Ener",
            "Economy float text economy offset on the world Z",draw::EconomyOverlaySettings::energy.z}; // 0x108ba70
        TConVar<int> stretchCursorClumpRange{registry,"ui_StretchCursorClumpRange",
            "Stretch cursor range when in strategic view.",StrategicSettings::stretchCursorClumpRange}; // 0x1091710
        WorldViewConsole worldView{registry};
        TConVar<bool> unlockCampaign{registry,"ui_CampaignUnlock",
            "Enabling this unlocks the campaign",CampaignState::unlock};          // 0x1092ca0, 0x10c0680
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
        TConVar<float> skewBase{registry,"wld_SkewRateAdjustBase",
            "How much to adjust the sim rate based on one beat of skew.",UserFrameTiming::skewBase}; // 0x108d150
        TConVar<float> skewMax{registry,"wld_SkewRateAdjustMax",
            "Max amount to adjust the sim rate due to skew.",UserFrameTiming::skewMax}; // 0x108d190
        WldSessionConsole sessionCommands{registry,simCommands.context};
        TConVar<bool> runFree{registry,"wld_RunWithTheWind",
            "If true, run beats as fast as we can.",UserFrameTiming::runFree}; // 0x108d5e0
        WldViewCommands viewCommands{registry,simCommands.context};
        TConVar<float> syncLOD{registry,"ren_SyncTerrainLOD",
            "Distance at which to start display terrain sync changes",UserWorldSettings::syncTerrainLOD}; // 0x108d940
        TConVar<int> teamChannels{registry,"ren_TeamColorLookupCount",
            "Number of 'channels' in team color lookup texture.",UserWorldSettings::teamColorLookupCount}; // 0x108e190
        TConVar<float> maxSnap{registry,"joy_maxSnapDistance",
            "Max range that a building can snap to another nearby building",UserWorldSettings::maxSnapDistance}; // 0x108e1d0
        TConVar<float> buildRange{registry,"joy_resourcebuildrange",
            "Joystick Resource Build Snap-To Range",UserWorldSettings::resourceBuildRange}; // 0x108e210
        TConVar<int> fog{registry,"ren_FogIntensity","intensity of gray fog",UserFog::intensity}; // 0x108dd50
        CConFunc toggleVoice{registry,"UIToggleVoice",
            "UIToggleVoice - Called on key bound request to activate voice recording.",
            [](const ConsoleArgs&) { CVoice::Get().ToggleRecording(); }};      // 0x108ed40, 0xb064f0
        TConVar<float> tooltipTime{registry,"ui_ToolTipHoverTime",
            "When tool tips are enabled, the amount of time (in seconds) before the tip is displayed.",
            ui::HudTooltipSettings::hoverTime};                                 // 0x1090a00
        TConVar<float> tooltipOffset{registry,"ui_ToolTipRenderOffset",
            "Number of pixels to nudge the tool tip to tweak tool tip positioning.",
            ui::HudTooltipSettings::renderOffset};                              // 0x1090a30
        TConVar<float> tooltipCheck{registry,"ui_ToolTipScreenCheck",
            "Number of pixels that a control is away from the screen edge to determine left/right positioning for tool tips.",
            ui::HudTooltipSettings::screenCheck};                               // 0x1090a60
        TConVar<float> objectiveTime{registry,"ui_ObjectiveMsgTime",
            "time (seconds) that an objective message is visible before displaying the next objective",
            ui::ObjectiveTiming::messageTime};                                 // 0x1091220
        TConVar<float> objectiveDelay{registry,"ui_ObjectiveMsgDelay",
            "time (seconds) that no objective message is displayed between consecutive messages",
            ui::ObjectiveTiming::messageDelay};                                // 0x1091250
        TConVar<float> objectiveBlink{registry,"ui_ObjectiveBlinkSpeed",
            "time (seconds) that it takes for a new objective of the PC to blink",
            ui::ObjectiveTiming::blinkSpeed};                                  // 0x1091280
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
draw::FrameDumpConsole& draw::FrameDumpConsole::Get() { return GetDefaults().frameDump; }
UIKeyMap& UIKeyMap::Get() { return GetDefaults().keyMap; }
UIConsole& UIConsole::Get() { return GetDefaults().userInterface; }
UserSpawnConsole& UserSpawnConsole::Get() { return GetDefaults().spawn; }
CameraList& CameraList::Get() { return GetDefaults().cameras; }
GpNavConsole& GpNavConsole::Get() { return GetDefaults().gpnav; }
NavigationDebugCommands& NavigationDebugCommands::Get() { return GetDefaults().navigation; }
EmitterConsole& EmitterConsole::Get() { return GetDefaults().emitters; }
SimConsoleCommands& SimConsoleCommands::Get() { return GetDefaults().simCommands; }

} // namespace Moho
