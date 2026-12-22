#pragma once
#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>

namespace worldviewvars {
using U=unsigned;
struct Entry { const char* name; bool flag; };
constexpr Entry vars[]{
    {"joy_cameraRotateRate",false},
    {"joy_cameraZoomRate",false},
    {"joy_invertRightYAxis",true},
    {"cam_AllowPivot",true},
    {"cam_AutoResetPivot",true},
    {"cam_DefaultMiniLOD",false},
    {"ui_ArrowKeysScrollView",true},
    {"ui_ScreenEdgeScrollView",true},
    {"ui_SelectZoomLevel",false},
    {"ui_SelectZoomLevelNear",false},
    {"ui_SelectZoomLevelFar",false},
    {"ui_SelectZoomLevelVeryFar",false},
    {"ui_SelectToleranceNear",false},
    {"ui_SelectToleranceFar",false},
    {"ui_SelectToleranceVeryFar",false},
    {"ui_DisableCursorFixing",true},
    {"ui_ExtractSnapTolerance",false},
    {"ui_MinExtractSnapPixels",false},
    {"ui_MaxExtractSnapPixels",false},
    {"ui_EnableCameraSnapBack",true},
    {"joy_MagnetismEnable",true},
    {"joy_MagnetismMinCutoff",false},
    {"joy_MagnetismMaxCutoff",false},
    {"joy_MagnetismInRange",false},
    {"joy_MagnetismOutRange",false},
    {"joy_MagnetismMobileRangeMod",false},
    {"joy_MagnetismAirRangeMod",false},
    {"joy_MagnetismDefaultMagStr",false},
    {"joy_MagnetismMobileMagStr",false},
    {"joy_MagnetismAirMagStr",false},
    {"joy_UseCameraMultiplier",true},
    {"joy_CameraStandardRotateEnabled",true},
    {"joy_CameraInvertXRotate",true},
    {"joy_SDB_DistancePercentMin",false},
    {"joy_SDB_DistancePercentSet",false},
    {"joy_SDB_DistancePercentMax",false},
    {"ui_KeyboardPanSpeed",false},
    {"ui_KeyboardPanAccelerateMultiplier",false},
    {"ui_KeyboardRotateSpeed",false},
    {"ui_KeyboardRotateAccelerateMultiplier",false},
};
constexpr U count=sizeof(vars)/sizeof(vars[0]);
inline void Check(bool ok) { if (!ok) std::abort(); }
template<class Host> int Run(int argc,char** argv) {
    Host host;
    for (auto& var:vars) host.Describe(var.name);
    host.Values();
    auto n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        auto& var=vars[i%count];
        char command[128];
        if (var.flag) std::snprintf(command,sizeof command,"%s %d",var.name,int((i/count)%2));
        else std::snprintf(command,sizeof command,"%s %.5f",var.name,double(int(i*97%500)-75)*.125);
        host.Set(command);
        host.Values();
    }
    return 0;
}
} // namespace worldviewvars
