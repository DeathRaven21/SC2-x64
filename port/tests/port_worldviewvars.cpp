#include "worldviewvars_fixture.h"
#include "Console.h"
#include "WorldViewSettings.h"

namespace worldviewvars {
using namespace Moho;
struct Native {
    void Describe(const char* name) {
        auto* variable=Console::Get().Find(name);
        Check(variable!=nullptr);
        std::printf("%s [%s]\n",variable->Name(),variable->Help());
    }
    void Values() {
        using S=WorldViewSettings;
        for (float value:{
                S::cameraRotateRate,
                S::cameraZoomRate,
                S::defaultMiniLOD,
                S::selectZoomLevel,
                S::selectZoomLevelNear,
                S::selectZoomLevelFar,
                S::selectZoomLevelVeryFar,
                S::selectToleranceNear,
                S::selectToleranceFar,
                S::selectToleranceVeryFar,
                S::extractSnapTolerance,
                S::minExtractSnapPixels,
                S::maxExtractSnapPixels,
                S::magnetismMinCutoff,
                S::magnetismMaxCutoff,
                S::magnetismInRange,
                S::magnetismOutRange,
                S::magnetismMobileRangeMod,
                S::magnetismAirRangeMod,
                S::magnetismDefaultMagStr,
                S::magnetismMobileMagStr,
                S::magnetismAirMagStr,
                S::stickZoomMin,
                S::stickZoomSet,
                S::stickZoomMax,
                S::keyboardPanSpeed,
                S::keyboardPanMultiplier,
                S::keyboardRotateSpeed,
                S::keyboardRotateMultiplier,
             }) std::printf(" %08x",floats::Bits(value));
        for (bool value:{
                S::invertRightYAxis,
                S::allowPivot,
                S::autoResetPivot,
                S::arrowKeysScrollView,
                S::screenEdgeScrollView,
                S::disableCursorFixing,
                S::enableCameraSnapBack,
                S::magnetismEnable,
                S::useCameraMultiplier,
                S::standardRotateEnabled,
                S::invertXRotate,
             }) std::printf(" %u",U(value));
        std::puts("");
    }
    void Set(const char* text) { Console::Get().Execute(text); }
};
} // namespace worldviewvars

int main(int argc,char** argv) { return worldviewvars::Run<worldviewvars::Native>(argc,argv); }
