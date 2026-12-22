#pragma once
#include "CommandLine.h"

namespace Moho::draw {
struct SceneRenderSettings {
    static inline bool renderNothing=false;                                 // 0x18ca566
    static inline bool oblivion=false;                                      // 0x18ca567
    static inline bool ui=true;                                             // 0x1526872
    static inline bool fx=true;                                             // 0x1526873
    static inline bool showWireframe=false;                                 // 0x18ca56c
    static inline bool playableBoundary=true;                               // 0x15268b0
    static inline bool ranges=true;                                         // 0x15268b1
    static inline bool distanceFog=true;                                    // 0x15268b2
    static inline bool bloom=true;                                          // 0x15268b3
    static inline bool depthOfField=true;                                   // 0x15268b4
    static inline bool onlyFirstView=false;                                 // 0x18ca56d
    static inline bool terrainMips=false;                                   // 0x18ca56e
    static inline bool terrainNormals=false;                                // 0x18ca56f
    static inline bool terrainDynamicLights=true;                           // 0x15268b5
    static inline bool terrainDynamicDecals=true;                           // 0x15268b6
    static inline bool terrain=true;                                        // 0x15268b7
    static inline bool unitMips=false;                                      // 0x18ca570
    static inline bool unitNormals=false;                                   // 0x18ca571
    static inline bool unitLODs=false;                                      // 0x18ca572
    static inline bool debugShadowColor=false;                              // 0x18ca573
    static inline unsigned shadowColor=0;                                   // 0x18ca574
    static inline bool resolveSceneDepth=true;                              // 0x15268b8
    static inline bool water=true;                                          // 0x15268b9
    static inline unsigned clearColor=0;                                    // 0x18ca578
    static inline bool skyDome=true;                                        // 0x15268ba
    static inline bool fogOfWar=true;                                       // 0x15268bb
    static inline float fogOfWarFeather=6.0f;                               // 0x15268bc
    static inline float fogOfWarShrink=0.5f;                                // 0x15268c0
    static inline float intelFeather=4.0f;                                  // 0x15268c4
    static inline float intelNearZoomAmount=0.4f;                           // 0x15268c8
    static inline float intelFarZoomAmount=1.0f;                            // 0x15268cc
    static inline bool showBoneNames=true;                                  // 0x15268d0
    static inline bool hideSecondary=false;                                 // 0x18ca57c
    static inline bool mouseAutoFocus=false;                                // 0x18ed498
    static inline bool showControlUnderMouse=false;                         // 0x18ca57d
    static inline bool enableHook=true;                                     // 0x15268d1
    static inline bool showAnimInfo=false;                                  // 0x18ca57e
    static inline bool showUserThreadAnimInfo=false;                        // 0x18ca57f
    static inline bool showSoundInfo=false;                                 // 0x18ca580
    static inline bool showBoneBounds=false;                                // 0x18ca581
    static inline bool showEntityRoot=false;                                // 0x18ca582
    static inline bool showFrameTime=false;                                 // 0x18ca590
    static inline bool showFrameTimes=false;                                // 0x18ca591
    static inline float frameTimeSeconds=1.0f;                              // 0x15268dc
    static inline bool showNetworkStats=false;                              // 0x18ca592
    static inline bool showBandwidthUsage=false;                            // 0x18ca593

    static void Configure(const CommandLine& args) {                         // 0x10895a0
        mouseAutoFocus=args.Find("/mouseautofocus");
    }
};

struct ScreenSnapSettings {
    static inline int rows=4,columns=4;                                      // 0x15268d4, 0x15268d8
    static inline bool snap=false;                                           // 0x18ca583
    static inline unsigned sequence=0;                                       // 0x18f9530
};
} // namespace Moho::draw
