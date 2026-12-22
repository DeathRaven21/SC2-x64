#include "WorldViewSettings.h"

namespace Moho {
WorldViewConsole::WorldViewConsole(Console& console)
    : cameraRotateRate(console,"joy_cameraRotateRate",                        // 0x1092130
          "Joystick Camera Rotation Rate",
          WorldViewSettings::cameraRotateRate),
      cameraZoomRate(console,"joy_cameraZoomRate",                            // 0x1092160
          "Joystick Camera Zoom Rate",
          WorldViewSettings::cameraZoomRate),
      invertRightYAxis(console,"joy_invertRightYAxis",                        // 0x1092190
          "Joystick Right Thumbstick Invert Y-Axis",
          WorldViewSettings::invertRightYAxis),
      allowPivot(console,"cam_AllowPivot",                                    // 0x10921f0
          "Allow camera to spin with space bar held down",
          WorldViewSettings::allowPivot),
      autoResetPivot(console,"cam_AutoResetPivot",                            // 0x1092220
          "Camera reverts to normal view when space bar is let go",
          WorldViewSettings::autoResetPivot),
      defaultMiniLOD(console,"cam_DefaultMiniLOD",                            // 0x1092250
          "Default LOD for mini-map",
          WorldViewSettings::defaultMiniLOD),
      arrowKeysScrollView(console,"ui_ArrowKeysScrollView",                   // 0x1092280
          "Toggle if the arrow keys scroll the main view",
          WorldViewSettings::arrowKeysScrollView),
      screenEdgeScrollView(console,"ui_ScreenEdgeScrollView",                 // 0x10922b0
          "Toggle if the mouse on the sides of the main window will scroll the view (fullscreen only)",
          WorldViewSettings::screenEdgeScrollView),
      selectZoomLevel(console,"ui_SelectZoomLevel",                           // 0x10922e0
          "Zoom Level boundary used by ui_SelectTolerance",
          WorldViewSettings::selectZoomLevel),
      selectZoomLevelNear(console,"ui_SelectZoomLevelNear",                   // 0x1092310
          "Zoom Level boundary used by ui_SelectTolerance",
          WorldViewSettings::selectZoomLevelNear),
      selectZoomLevelFar(console,"ui_SelectZoomLevelFar",                     // 0x1092340
          "Zoom Level boundary used by ui_SelectTolerance",
          WorldViewSettings::selectZoomLevelFar),
      selectZoomLevelVeryFar(console,"ui_SelectZoomLevelVeryFar",             // 0x1092370
          "Zoom Level boundary used by ui_SelectTolerance",
          WorldViewSettings::selectZoomLevelVeryFar),
      selectToleranceNear(console,"ui_SelectToleranceNear",                   // 0x10923d0
          "Sets the unit click tolerance (in pixels) for selection.  Increase this to make units have a larger selection box.",
          WorldViewSettings::selectToleranceNear),
      selectToleranceFar(console,"ui_SelectToleranceFar",                     // 0x1092400
          "Sets the unit click tolerance (in pixels) for selection.  Increase this to make units have a larger selection box.",
          WorldViewSettings::selectToleranceFar),
      selectToleranceVeryFar(console,"ui_SelectToleranceVeryFar",             // 0x1092430
          "Sets the unit click tolerance (in pixels) for selection.  Increase this to make units have a larger selection box.",
          WorldViewSettings::selectToleranceVeryFar),
      disableCursorFixing(console,"ui_DisableCursorFixing",                   // 0x1092460
          "Allows you to toggle the cursor fixing functionality that is used for the mouse-controlled camera spinning/scrolling",
          WorldViewSettings::disableCursorFixing),
      extractSnapTolerance(console,"ui_ExtractSnapTolerance",                 // 0x1092490
          "Sets the extraction unit 'snap-to' tolerance (in meters) for building.  Increase this to make it easier to auto-snap to extraction sites.",
          WorldViewSettings::extractSnapTolerance),
      minExtractSnapPixels(console,"ui_MinExtractSnapPixels",                 // 0x10924c0
          "Allows us to put a pixel cap on the snap tolerance (in case we are zoomed out relatively far).",
          WorldViewSettings::minExtractSnapPixels),
      maxExtractSnapPixels(console,"ui_MaxExtractSnapPixels",                 // 0x10924f0
          "Allows us to put a pixel cap on the snap tolerance (in case we are zoomed in close).",
          WorldViewSettings::maxExtractSnapPixels),
      enableCameraSnapBack(console,"ui_EnableCameraSnapBack",                 // 0x1092520
          "Enables/Disables camera snap-back",
          WorldViewSettings::enableCameraSnapBack),
      magnetismEnable(console,"joy_MagnetismEnable",                          // 0x10925b0
          "Enables/Disables cursor-to-unit magnetism",
          WorldViewSettings::magnetismEnable),
      magnetismMinCutoff(console,"joy_MagnetismMinCutoff",                    // 0x10925e0
          "Sets the minimum deflection (as a ratio of Joystick::AXIS_RANGE) of the analog thumbstick below which cursor-to-unit magnetism turns off",
          WorldViewSettings::magnetismMinCutoff),
      magnetismMaxCutoff(console,"joy_MagnetismMaxCutoff",                    // 0x1092610
          "Sets the maximum deflection (as a ratio of Joystick::AXIS_RANGE) of the analog thumbstick over which cursor-to-unit magnetism turns off",
          WorldViewSettings::magnetismMaxCutoff),
      magnetismInRange(console,"joy_MagnetismInRange",                        // 0x1092640
          "Sets the distance at which cursor-to-unit magnetism triggers",
          WorldViewSettings::magnetismInRange),
      magnetismOutRange(console,"joy_MagnetismOutRange",                      // 0x1092670
          "Sets the distance at which cursor-to-unit magnetism will return to last target",
          WorldViewSettings::magnetismOutRange),
      magnetismMobileRangeMod(console,"joy_MagnetismMobileRangeMod",          // 0x10926a0
          "Multiplier applied to joy_MagnetismInRange for mobile units",
          WorldViewSettings::magnetismMobileRangeMod),
      magnetismAirRangeMod(console,"joy_MagnetismAirRangeMod",                // 0x10926d0
          "Multiplier applied to joy_MagnetismInRange for air units",
          WorldViewSettings::magnetismAirRangeMod),
      magnetismDefaultMagStr(console,"joy_MagnetismDefaultMagStr",            // 0x1092700
          "Default Magnetism strength - how much of the spatial difference is overcome each update",
          WorldViewSettings::magnetismDefaultMagStr),
      magnetismMobileMagStr(console,"joy_MagnetismMobileMagStr",              // 0x1092730
          "Magnetism strength for mobile units",
          WorldViewSettings::magnetismMobileMagStr),
      magnetismAirMagStr(console,"joy_MagnetismAirMagStr",                    // 0x1092760
          "Magnetism strength for air units",
          WorldViewSettings::magnetismAirMagStr),
      useCameraMultiplier(console,"joy_UseCameraMultiplier",                  // 0x1092790
          "Should we use the camera multiplier based on the analog value to control camera panning speed?",
          WorldViewSettings::useCameraMultiplier),
      standardRotateEnabled(console,"joy_CameraStandardRotateEnabled",        // 0x10927c0
          "When enabled, the user can rotate the camera without being in the rotate mode.",
          WorldViewSettings::standardRotateEnabled),
      invertXRotate(console,"joy_CameraInvertXRotate",                        // 0x10927f0
          "Inverts the camera rotation",
          WorldViewSettings::invertXRotate),
      stickZoomMin(console,"joy_SDB_DistancePercentMin",                      // 0x1092820
          "Min range percentage of zoom to stick at",
          WorldViewSettings::stickZoomMin),
      stickZoomSet(console,"joy_SDB_DistancePercentSet",                      // 0x1092850
          "Percentage of zoom to stick at",
          WorldViewSettings::stickZoomSet),
      stickZoomMax(console,"joy_SDB_DistancePercentMax",                      // 0x1092880
          "Max range percentage of zoom to stick at",
          WorldViewSettings::stickZoomMax),
      keyboardPanSpeed(console,"ui_KeyboardPanSpeed",                         // 0x10928b0
          "How fast arrow keys pans camera",
          WorldViewSettings::keyboardPanSpeed),
      keyboardPanMultiplier(console,"ui_KeyboardPanAccelerateMultiplier",     // 0x10928e0
          "How much faster the camera pans when accelerated",
          WorldViewSettings::keyboardPanMultiplier),
      keyboardRotateSpeed(console,"ui_KeyboardRotateSpeed",                   // 0x1092910
          "How fast ins/del rotate camera",
          WorldViewSettings::keyboardRotateSpeed),
      keyboardRotateMultiplier(console,"ui_KeyboardRotateAccelerateMultiplier",// 0x1092940
          "How much faster the camera rotates when accelerated",
          WorldViewSettings::keyboardRotateMultiplier) {}
} // namespace Moho
