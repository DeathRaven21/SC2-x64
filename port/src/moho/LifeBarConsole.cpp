#include "LifeBarConsole.h"

namespace Moho::draw {
LifeBarConsole::LifeBarConsole(Console& c,LifeBarSettings& v)
    : heightVar(c,"ui_lifebarHeight",                       // 0x108bc40
          "height of health/fuel bar in ogrids",v.style.height),
      widthVar(c,"ui_LifebarWidth",                       // 0x108bc80
          "width of health/fuel bar in ogrids",v.style.width),
      distanceVar(c,"ui_LifebarLOD",                       // 0x108bcc0
          "LOD Cutoff for health bars",v.style.distance),
      offsetVar(c,"ui_LifebarOffset",                       // 0x108bd00
          "Y Offset in ogrids of all lifebars",v.style.offset),
      enabledVar(c,"ui_RenderUnitBars",                       // 0x108bd40
          "render unit life/fuel bars?",v.enabled),
      nisEnabledVar(c,"ui_NisRenderUnitBars",                       // 0x108bd80
          "render unit life/fuel bars, during NIS?",v.nisEnabled),
      forceEnemyVar(c,"ui_ForceLifbarsOnEnemy",                       // 0x108bdc0
          "force lifebars on for enemy units",v.forceEnemy),
      namesVar(c,"ui_RenderCustomNames",                    // 0x108be80
          "toggle custom name display",v.names),
      nameColorVar(c,"ui_CustomNameColor",                    // 0x108bec0
          "Color of the custom name display",v.nameColor),
      fontSizeVar(c,"ui_CustomNameFontSize",                    // 0x108bf00
          "Point size of the custom name display",v.fontSize),
      fontFaceVar(c,"ui_CutsomNameFont",                    // 0x108bf60
          "Font family name of the custom name display",v.fontFace),
      groupsVar(c,"ui_RenderSelectionSetNames",                    // 0x108bfa0
          "toggle selection set names on/off",v.groups),
      groupColorVar(c,"ui_SelectionSetNamesColor",                    // 0x108bfe0
          "Color of the selection set names",v.groupColor),
      blinkRateVar(c,"ui_FuelEmptyBlinkRate",                       // 0x108c060
          "Blink timer scale for empty fuel",v.style.blinkRate),
      highVar(c,"ui_LifeBarGoodColor",                       // 0x108c0e0
          "The color of the lifebar when there is good health",v.style.high),
      mediumVar(c,"ui_LifeBarMedColor",                       // 0x108c120
          "The color of the lifebar when there is medium health",v.style.medium),
      lowVar(c,"ui_LifeBarBadColor",                       // 0x108c160
          "The color of the lifebar when there is poor health",v.style.low),
      highThresholdVar(c,"ui_LifeBarGoodCutoff",                       // 0x108c1a0
          "The percent of health where the life bar changes from medium to good",v.style.highThreshold),
      lowThresholdVar(c,"ui_LifeBarBadCutoff",                       // 0x108c1e0
          "The percent of health where the life bar changes from bad to medium",v.style.lowThreshold),
      fuelVar(c,"ui_FuelBarColor",                       // 0x108c220
          "The color of the secondary Fuel bar",v.style.fuel),
      emptyFuelVar(c,"ui_FuelWarningColor",                       // 0x108c260
          "The color of the feul warning flash",v.style.emptyFuel),
      shieldVar(c,"ui_ShieldBarColor",                       // 0x108c2a0
          "The color of the secondary Shield bar",v.style.shield),
      progressVar(c,"ui_ProgressBarColor",                       // 0x108c2e0
          "The color of the secondary Construction Progress bar",v.style.progress) {}
} // namespace Moho::draw
