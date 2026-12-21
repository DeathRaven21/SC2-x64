#pragma once
#include "Blueprint.h"
#include <vector>

namespace Moho {
struct CVirtualFileSystem;

class RMeshMaterialBlueprint {
public:
    int mIndex=0;
    std::string mDiffuseName,mDiffuseSampler;
    std::string mNormalName,mNormalSampler;
    std::string mMaskName,mMaskSampler;
    std::string mTeamName,mTeamSampler;
    std::string mRampName,mRampSampler;
    std::string mDamageName,mDamageSampler;
    std::string mDetailName,mDetailSampler;
    std::string mEffectName,mEffectSampler;
    std::string mShaderFile,mShaderPrefix,mShaderMacros,mShaderState;
    int mSetOrdinal=0;

    void PostLoad(const std::string& source,int setOrdinal,CVirtualFileSystem*);
};

class RMaterialSetBlueprint {
public:
    int mIndex=0;
    std::string mName;
    std::vector<RMeshMaterialBlueprint> mMaterials;
    int mOrdinal=0;

    void PostLoad(const std::string& source,int ordinal,CVirtualFileSystem*);
};

class RMeshBlueprintLOD {
public:
    std::string mMeshName;
    float mLODCutoff=1000;
    int mOrdinal=0;
    bool mLODReduceImmune=false;
    std::vector<RMaterialSetBlueprint> mMaterialSets;

    void PostLoad(const std::string& source,int ordinal,bool immune,CVirtualFileSystem*);
};

class RMeshBlueprint : public RBlueprint {
public:
    using RBlueprint::RBlueprint;                                             // 0x5acd60
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RMeshBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
    void PostLoad() override;
    void PostLoad(CVirtualFileSystem*);

    std::vector<RMeshBlueprintLOD> mLODs;
    float mIconFadeInZoom=0;
    int mSortOrder=0;
    float mUniformScale=1;
    bool mShowIconInStrategicMode=true,mCastShadow=true,mReflectInWater=true;
    bool mClippedByWater=false,mDrawAfterWater=false,mLODReduceImmune=false;
    int mUnknown84=1;                                                         // 0x5acdb5
};

void MESH_RegisterReflection();
} // namespace Moho
