#include "IndicatorConsole.h"
#include "BuildOrderOverlay.h"

namespace Moho::draw {
IndicatorConsole::IndicatorConsole(Console& console,IndicatorSettings& v,ResourceIconSettings& r)
    : enabledVar(console,"UI_RenResources",                    // 0x108c850
          "toggle resource icons on/off",r.enabled),
      distanceVar(console,"UI_ResourceLODCutoff",              // 0x108c890
          "When to draw icons instead of resource deposit textures",r.distance),
      scaleVar(console,"ui_ResourceSize",                      // 0x108c8d0
          "Scale at which to draw the resource strategic icons",r.scale),
      selectionMeshesVar(console,"ren_SelectionMeshes",        // 0x1089db0
          "Toggle selection mesh rendering",v.selectionMeshes),
      cullVolumeVar(console,"ren_CullVolume",                  // 0x1089df0
          "Toggle cull volume rendering",v.cullVolume),
      interpolatedSphereVar(console,"ren_InterpolatedSphere",  // 0x1089e30
          "Toggle interpolated sphere rendering",v.interpolatedSphere),
      renderSpatialDBVar(console,"ren_RenderSpatialDB",        // 0x1089e70
          "toggle rendering of AABBs in the renderers spatialDB",v.renderSpatialDB),
      sessionSpatialDBVar(console,"ren_SessionSpatialDB",      // 0x1089eb0
          "toggle rendering of AABBs in the session spatialDB",v.sessionSpatialDB),
      freeCameraVar(console,"cam_Free",                        // 0x10921c0
          "Allow the camera to remain rotated",v.freeCamera),
      renderIconOverlaysVar(console,"ui_RenderIconOverlays",   // 0x1092550
          "Render Icon overlays",v.renderIconOverlays),
      minThicknessVar(console,"ui_FootprintMinThickness",      // 0x108bbb0
          "Mimimum render size for the footprint outline.",footprintMinThickness) {}
} // namespace Moho::draw
