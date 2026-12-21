#pragma once
#include "STICollections.h"
#include "STIStringMap.h"
#include "SimulationEnums.h"

namespace Moho {
class CD3DFileBatchTexture;
class RScmResource;

// 0x6099c0. Offsets in unresolved names refer to the original 0x120-byte
// record. The native object owns its resources, the mesh blueprint is borrowed.
struct SSTIEntityVariableData {
    SSTIEntityVariableData()=default;
    SSTIEntityVariableData(const SSTIEntityVariableData&);                      // 0x61fce0
    SSTIEntityVariableData& operator=(const SSTIEntityVariableData&);            // 0x760930
    ~SSTIEntityVariableData()=default;                                         // 0x621170

    std::shared_ptr<RScmResource> mScmResource;
    RMeshBlueprint* mMesh=nullptr;
    gpg::Vector3 mUnknown0C{1,1,1};
    int mUnknown18=0;
    float mUnknown1C[3]{};
    VTransform mTransform28{{1,0,0,0},{}};
    VTransform mTransform44{{1,0,0,0},{}};
    float mUnknown60=1,mUnknown64=1;
    EntId mUnknown68{0xf0000000u};
    STIAttachments mAttachments;
    STIOrnaments mOrnaments;
    STIUVManipulators mUVManipulators;
    STIAnimations mUserAnimations;
    EVisibilityMode mVisibility=VIZMODE_Always;
    ELayer mLayer=LAYER_None;
    // 0x761e60 loads this local icon using the file batch cache. The record
    // copies its shared owner but neither archive callback touches the slot.
    std::shared_ptr<CD3DFileBatchTexture> mStrategicIcon;
    EntityAttributes mAttributes{};
    STISharedStrings mStrings;
    int mUnknown110=0;
    bool mUnknown114=false,mUnknown115=false,mUnknown116=false,mUnknown117=false;
    bool mUnknown118=false,mUnknown119=true,mUnknown11A=false;
};

void STI_RegisterEntityVariable();

} // namespace Moho
