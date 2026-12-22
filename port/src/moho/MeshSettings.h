#pragma once

namespace Moho::draw {
struct MeshSettings {
    inline static bool skinned=true;                                          // 0x1526907
    inline static bool staticMeshes=true;                                     // 0x1526940
    inline static float dissolve=20;                                          // 0x1526944
    inline static float dissolveCutoff=.2f;                                   // 0x1526948
    inline static int maxHires=100;                                           // 0x152694c
    inline static int maxLores=200;                                           // 0x1526950
    inline static bool showMaterials=false;                                   // 0x18ca552
    inline static bool allowLoading=true;                                     // 0x1526941
    inline static bool allowStreaming=false;                                  // 0x18ca553
    inline static int lowMemoryLimit=20;                                      // 0x1526954
    inline static int lowMemoryPad=10;                                        // 0x1526958
    inline static int forceLOD=-1;                                            // 0x152695c
    inline static int reduceLOD=0;                                            // 0x18ca558
    inline static bool showBoneWeights=false;                                 // 0x18ca564
};
} // namespace Moho::draw
