#include "StrategicIconConsole.h"

namespace Moho::draw {
StrategicIconConsole::StrategicIconConsole(Console& console,StrategicIconSettings& v)
    : enabledVar(console,"ui_RenderIcons",                             // 0x108be00
          "toggle strategic icons on/off",v.enabled),
      nisEnabledVar(console,"ui_NisRenderIcons",                       // 0x108be40
          "nis toggle for strat icons, also removes pause and diabled icons",v.nisEnabled),
      blinkRateVar(console,"ui_StrategicIconBlinkRate",                // 0x108c020
          "Blink timer scale for strategic icons on damage",v.blinkRate),
      blinkDurationVar(console,"ui_StrategicIconBlinkDuration",        // 0x108c0a0
          "How long to blink icon when unit is damage",v.blinkDuration),
      alwaysVar(console,"ui_AlwaysRenderStrategicIcons",               // 0x108c320
          "When true, strategic icons always render, even when zoomed in",v.always),
      scaleVar(console,"ui_IconSize",                                  // 0x108c360
          "Scale at which to draw the strategic icons",v.scale),
      clumpingIconsVar(console,"ui_ClumpingIcons",                     // 0x108c3a0
          "Turn on clumping icons on strategic view",v.clumpingIcons),
      useZoomVar(console,"ui_ClumpShowIconsAtZoom",                    // 0x108c3e0
          "Show unit icons at the same zoom level that strategic view kicks in.",v.useZoom),
      clumpingAlphaVar(console,"ui_ClumpingAlphaModifier",             // 0x108c420
          "Alpha modifier to apply to the strategic icon color when the mode is enabled.",v.clumpingAlpha),
      zoomDistanceVar(console,"ui_ClumpingZoomDist",                   // 0x108c460
          "Multiplier to apply to the camera's max zoom for when we enable the clumping visualization",v.zoomDistance) {}
} // namespace Moho::draw
