#pragma once
#include "ConsoleVariables.h"
#include "MeshSettings.h"

namespace Moho::draw {
class MeshConsole {
public:
    explicit MeshConsole(Console& console):registry(console) {}
private:
    static void Rebatch(const ConsoleArgs&);                                  // 0x9ee3d0
    Console& registry;
    TConVar<bool> skinned{registry,"ren_MeshSkinned",                         // 0x10884e0
        "toggle rendering of meshes which have and use skeletons",MeshSettings::skinned};
    TConVar<bool> staticMeshes{registry,"ren_MeshStatic",                     // 0x1088520
        "toggle rendering of meshes which do not have or ignore skeletons",MeshSettings::staticMeshes};
    TConVar<float> dissolve{registry,"ren_MeshDissolve",                      // 0x1088560
        "Fade mesh alpha from 1.0 to 0.0",MeshSettings::dissolve};
    TConVar<float> dissolveCutoff{registry,"ren_MeshDissolveCutoff",          // 0x10885a0
        "",MeshSettings::dissolveCutoff};
    TConVar<int> maxHires{registry,"ren_MaxHiresMaterials",                   // 0x10885e0
        "Number of materials to allow to be hires, at one time.",MeshSettings::maxHires};
    TConVar<int> maxLores{registry,"ren_MaxLoresMaterials",                   // 0x1088620
        "Total number of materials to allow to be hires or lores at once.  Everything else will be Nores.",MeshSettings::maxLores};
    TConVar<bool> showMaterials{registry,"ren_ShowMeshMaterialsList",         // 0x1088660
        "Show one frame's mMaterialPool.",MeshSettings::showMaterials};
    TConVar<bool> allowLoading{registry,"ren_allowMeshMaterialLoading",       // 0x10886a0
        "Allow the mesh material fetcher thread to load textures.  Disable for debugging.",MeshSettings::allowLoading};
    TConVar<bool> allowStreaming{registry,"ren_allowMeshMaterialStreaming",   // 0x10886e0
        "Allow the mesh material loader to stream high/low/no resolution textures in/out.",MeshSettings::allowStreaming};
    TConVar<int> lowMemoryLimit{registry,"mem_lowMemoryLimitLower",           // 0x1088720
        "Below this free memory (MB), limit # of loaded textures.",MeshSettings::lowMemoryLimit};
    TConVar<int> lowMemoryPad{registry,"mem_lowMemoryLimitPad",               // 0x1088760
        "When ram rises this much above mem_lowMemoryLimitLower, we restore some textures.",MeshSettings::lowMemoryPad};
    TConVar<int> forceLOD{registry,"ren_forceLODLevel",                       // 0x10887a0
        "Force mesh LOD's to the given level, -1 to use standard LOD technique.",MeshSettings::forceLOD};
    TConVar<int> reduceLOD{registry,"ren_LODReduction",                       // 0x10887e0
        "Reduce the avaiable LOD's for each mesh by this amount",MeshSettings::reduceLOD};
    TConVar<bool> showBoneWeights{registry,"ren_ShowMaxBoneWeightCounts",     // 0x1088850
        "Display a message containing the max bone weight counts of meshes as they load?",MeshSettings::showBoneWeights};
    CConFunc rebatch{registry,"mesh_Rebatch","Override mesh batch settings",Rebatch}; // 0x10888a0
};
} // namespace Moho::draw
