#pragma once
#include "ConsoleVariables.h"

namespace Moho {
// Original shared world-view settings. The Lua camera defaults and the
// selected camera's own orbit/zoom values are separate.
struct WorldViewSettings {
    static inline float cameraRotateRate=.015000001f;                         // 0x152b8e8
    static inline float cameraZoomRate=.000015f;                              // 0x151de04
    static inline bool invertRightYAxis=false;                                // 0x18cad40
    static inline bool allowPivot=true;                                       // 0x151dc45
    static inline bool autoResetPivot=true;                                   // 0x151dc46
    static inline float defaultMiniLOD=1.8f;                                  // 0x151de08
    static inline bool arrowKeysScrollView=true;                              // 0x151dc47
    static inline bool screenEdgeScrollView=true;                             // 0x151de0c
    static inline float selectZoomLevel=400;                                  // 0x151de10
    static inline float selectZoomLevelNear=100;                              // 0x151de14
    static inline float selectZoomLevelFar=800;                               // 0x151de18
    static inline float selectZoomLevelVeryFar=1500;                          // 0x151de1c
    static inline float selectToleranceNear=30;                               // 0x151de24
    static inline float selectToleranceFar=6;                                 // 0x151de28
    static inline float selectToleranceVeryFar=3;                             // 0x151de2c
    static inline bool disableCursorFixing=false;                             // 0x18cad42
    static inline float extractSnapTolerance=20;                              // 0x151de30
    static inline float minExtractSnapPixels=20;                              // 0x151de34
    static inline float maxExtractSnapPixels=90;                              // 0x151de38
    static inline bool enableCameraSnapBack=false;                            // 0x18cad43
    static inline bool magnetismEnable=true;                                  // 0x151de0e
    static inline float magnetismMinCutoff=.1f;                               // 0x151de40
    static inline float magnetismMaxCutoff=.7f;                               // 0x151de44
    static inline float magnetismInRange=100;                                 // 0x151de48
    static inline float magnetismOutRange=.5f;                                // 0x151de4c
    static inline float magnetismMobileRangeMod=2;                            // 0x151de50
    static inline float magnetismAirRangeMod=6;                               // 0x151de54
    static inline float magnetismDefaultMagStr=0;                             // 0x18cad44
    static inline float magnetismMobileMagStr=.2f;                            // 0x151de58
    static inline float magnetismAirMagStr=.9f;                               // 0x151de5c
    static inline bool useCameraMultiplier=true;                              // 0x151de0f
    static inline bool standardRotateEnabled=true;                            // 0x151de60
    static inline bool invertXRotate=false;                                   // 0x18cad48
    static inline float stickZoomMin=.04f;                                    // 0x151de64
    static inline float stickZoomSet=.08f;                                    // 0x151de68
    static inline float stickZoomMax=.12f;                                    // 0x151de6c
    static inline float keyboardPanSpeed=5400;                                // 0x151de70
    static inline float keyboardPanMultiplier=4;                              // 0x151de74
    static inline float keyboardRotateSpeed=10;                               // 0x151de78
    static inline float keyboardRotateMultiplier=2;                           // 0x151de7c
};

class WorldViewConsole {
public:
    explicit WorldViewConsole(Console&);
private:
    TConVar<float> cameraRotateRate;
    TConVar<float> cameraZoomRate;
    TConVar<bool> invertRightYAxis;
    TConVar<bool> allowPivot;
    TConVar<bool> autoResetPivot;
    TConVar<float> defaultMiniLOD;
    TConVar<bool> arrowKeysScrollView;
    TConVar<bool> screenEdgeScrollView;
    TConVar<float> selectZoomLevel;
    TConVar<float> selectZoomLevelNear;
    TConVar<float> selectZoomLevelFar;
    TConVar<float> selectZoomLevelVeryFar;
    TConVar<float> selectToleranceNear;
    TConVar<float> selectToleranceFar;
    TConVar<float> selectToleranceVeryFar;
    TConVar<bool> disableCursorFixing;
    TConVar<float> extractSnapTolerance;
    TConVar<float> minExtractSnapPixels;
    TConVar<float> maxExtractSnapPixels;
    TConVar<bool> enableCameraSnapBack;
    TConVar<bool> magnetismEnable;
    TConVar<float> magnetismMinCutoff;
    TConVar<float> magnetismMaxCutoff;
    TConVar<float> magnetismInRange;
    TConVar<float> magnetismOutRange;
    TConVar<float> magnetismMobileRangeMod;
    TConVar<float> magnetismAirRangeMod;
    TConVar<float> magnetismDefaultMagStr;
    TConVar<float> magnetismMobileMagStr;
    TConVar<float> magnetismAirMagStr;
    TConVar<bool> useCameraMultiplier;
    TConVar<bool> standardRotateEnabled;
    TConVar<bool> invertXRotate;
    TConVar<float> stickZoomMin;
    TConVar<float> stickZoomSet;
    TConVar<float> stickZoomMax;
    TConVar<float> keyboardPanSpeed;
    TConVar<float> keyboardPanMultiplier;
    TConVar<float> keyboardRotateSpeed;
    TConVar<float> keyboardRotateMultiplier;
};
} // namespace Moho
