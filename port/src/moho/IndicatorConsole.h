#pragma once
#include "ConsoleVariables.h"
#include "ResourceIcons.h"

namespace Moho::draw {
struct IndicatorSettings {
    bool selectionMeshes=false;              // 0x18ca5b6
    bool cullVolume=false;                   // 0x18ca5b7
    bool interpolatedSphere=false;           // 0x18ca5c8
    bool renderSpatialDB=false;              // 0x18ca5c9
    bool sessionSpatialDB=false;             // 0x18ca5ca
    bool freeCamera=false;                   // 0x18cad41
    bool renderIconOverlays=true;            // 0x151de0d
};
inline IndicatorSettings defaultIndicators;

class IndicatorConsole {
public:
    explicit IndicatorConsole(Console&,IndicatorSettings& settings=defaultIndicators,
                              ResourceIconSettings& resources=defaultResourceIcons);
private:
    TConVar<bool> enabledVar;
    TConVar<float> distanceVar;
    TConVar<float> scaleVar;
    TConVar<bool> selectionMeshesVar;
    TConVar<bool> cullVolumeVar;
    TConVar<bool> interpolatedSphereVar;
    TConVar<bool> renderSpatialDBVar;
    TConVar<bool> sessionSpatialDBVar;
    TConVar<bool> freeCameraVar;
    TConVar<bool> renderIconOverlaysVar;
    TConVar<float> minThicknessVar;
};
} // namespace Moho::draw
