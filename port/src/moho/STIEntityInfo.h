#pragma once
#include "STIStates.h"
#include "TransformReflect.h"
#include <memory>

namespace gpg {
class ReadArchive;
class WriteArchive;
struct RRef;
}

namespace Moho {
class REntityBlueprint;
class RMeshBlueprint;
class RScaResource;

// Blueprint pointers borrow the rules catalog. Fields named by offset have
// verified archive types but their gameplay names are still unresolved.
struct SSTIEntityConstantData {                                               // 0x608d80
    EntId mEntity{0xf0000000u};
    REntityBlueprint* mBlueprint=nullptr;
    unsigned mUnknown08=0;
    bool mUnknown0C=true;
};

struct SSTIEntityAttachInfo {
    EntId mEntity{0xf0000000u};                                              // 0x60a0f0
};

struct SSTIEntityOrnamentInfo {
    RMeshBlueprint* mMesh=nullptr;                                          // 0x60a2e0
    VTransform mTransform{{1,0,0,0},{0,0,0}};
    unsigned mId=0,mBone=~0u;
    float mScale=1,mUnknown2C=0;
    bool mUnknown30=true,mUnknown31=false;
};

struct SSTIUVManipulatorInfo {
    float mValues[6]{};                                                     // 0x60a510
    unsigned mUnknown18=~0u;
};

struct SSTIUserThreadAnimationInfo {
    std::shared_ptr<RScaResource> mAnimation;
    unsigned mId=0,mStartTick=0;                                            // 0x60a730, 0x5ef150
    float mRate=1;
    bool mLooping=true;
};

struct EntityAttributes {
    unsigned mWords[8];
};
static_assert(sizeof(SSTIEntityAttachInfo)==4 && sizeof(SSTIUVManipulatorInfo)==28);
static_assert(sizeof(EntityAttributes)==32);

gpg::ReadArchive& ReadEntityPointer(gpg::ReadArchive&,REntityBlueprint*&,gpg::RRef* owner); // 0x605000
gpg::WriteArchive& WriteEntityPointer(gpg::WriteArchive&,REntityBlueprint*,gpg::RRef* owner); // 0x605060
gpg::ReadArchive& ReadMeshPointer(gpg::ReadArchive&,RMeshBlueprint*&,gpg::RRef* owner); // 0x611010
gpg::WriteArchive& WriteMeshPointer(gpg::WriteArchive&,RMeshBlueprint*,gpg::RRef* owner); // 0x611070

void STI_RegisterEntityInfo();
} // namespace Moho
