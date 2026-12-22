#pragma once
#include "ConsoleVariables.h"

namespace Moho::draw {
struct ProjectileIndicatorSettings {
    bool trails=false;                       // 0x18ca5e4
    int trailColor=int(0x80a80000u);         // 0x15266a0
    float halfWidth=2;                       // 0x15266a4
    int sampleInterval=5;                    // 0x15266a8
    bool icons=true;                         // 0x1526678
    float lod=250;                           // 0x152667c
    bool glow=true;                          // 0x1526679
    float glowMin=.01f;                      // 0x1526680
    float glowMax=.15f;                      // 0x1526684
    float glowPeriod=2;                      // 0x1526688
    bool yellow=true;                        // 0x152667a
    float scale480=2;                        // 0x152668c
};
inline ProjectileIndicatorSettings defaultProjectileIndicators;

class ProjectileConsole {
public:
    explicit ProjectileConsole(Console& c,ProjectileIndicatorSettings& p=defaultProjectileIndicators)
        : trails(c,"UI_RenProjectileArcs", // 0x108c4f0
              "toggle projectile trails on/off",p.trails),
          trailColor(c,"UI_RenProjectileTrailColor", // 0x108c530
              "ARGB value of the projectile trail",p.trailColor),
          halfWidth(c,"UI_RenProectileTrailWidth", // 0x108c570
              "The half width, in pixels, of the projectile trail",p.halfWidth),
          sampleInterval(c,"UI_RenProjectileArcsSampleInterval", // 0x108c5b0
              "How often the position is updated for the projectile trail",p.sampleInterval),
          icons(c,"UI_RenProjectileIcons", // 0x108c640
              "toggle projectile icons on/off",p.icons),
          lod(c,"UI_StrategicProjectileLOD", // 0x108c680
              "At what LODMetric do we draw projectile pixels on strategic view",p.lod),
          glow(c,"UI_RenProjectileGlow", // 0x108c6c0
              "Toggle projectile icon glow",p.glow),
          glowMin(c,"UI_RenProjectileGlowMin", // 0x108c700
              "Minimum glow alpha on projectile icon",p.glowMin),
          glowMax(c,"UI_RenProjectileGlowMax", // 0x108c740
              "Maximum glow alpha on projecile icon",p.glowMax),
          glowPeriod(c,"UI_RenProjectileGlowPeriod", // 0x108c780
              "The period in which the projectile icon glow will pulse from min to max to min",p.glowPeriod),
          yellow(c,"UI_forceWeaponsToYellow", // 0x108c7c0
              "Force all minimap weapon fire to yellow",p.yellow),
          scale480(c,"UI_ProjectileScale480", // 0x108c800
              "Scale at which to draw projectiles if we're in 480p",p.scale480) {}
private:
    TConVar<bool> trails;
    TConVar<int> trailColor;
    TConVar<float> halfWidth;
    TConVar<int> sampleInterval;
    TConVar<bool> icons;
    TConVar<float> lod;
    TConVar<bool> glow;
    TConVar<float> glowMin;
    TConVar<float> glowMax;
    TConVar<float> glowPeriod;
    TConVar<bool> yellow;
    TConVar<float> scale480;
};
} // namespace Moho::draw
