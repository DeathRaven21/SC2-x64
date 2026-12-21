#include "MeshBlueprint.h"
#include "BlueprintType.h"
#include "Disk.h"
#include "GameRules.h"
#include "PrefetchSet.h"
#include "gpg/RVectorType.h"
#include "gpg/Sort.h"

namespace Moho {
namespace {
bool Exists(const std::string& name,CVirtualFileSystem* fs) {
    if (!fs) fs=DISK_GetFileSystem();
    return fs && !fs->Resolve(name.c_str()).empty();
}

// The original stores the virtual candidate when the search succeeds,
// never the physical path returned by Resolve.
void Probe(std::string& out,std::string stem,CVirtualFileSystem* fs) {          // 0x56c880
    stem+=".dds";
    if (Exists(stem,fs)) out=std::move(stem);
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void DefineMaterial(BlueprintType<RMeshMaterialBlueprint>& type) { // 0x56c140
    using T=RMeshMaterialBlueprint;
    type.Field<int>("Index",offsetof(T,mIndex),"Index of this material");
    type.Field<std::string>("DiffuseName",offsetof(T,mDiffuseName),
        "Name of the diffuse map to use for this LOD");
    type.Field<std::string>("DiffuseSampler",offsetof(T,mDiffuseSampler),
        "Name of the diffuse sampler state to use for this LOD");
    type.Field<std::string>("NormalName",offsetof(T,mNormalName),"Name of the normal map to use for this LOD");
    type.Field<std::string>("NormalSampler",offsetof(T,mNormalSampler),
        "Name of the normal sampler state to use for this LOD");
    type.Field<std::string>("MaskName",offsetof(T,mMaskName),"Name of the mask map to use for this LOD");
    type.Field<std::string>("MaskSampler",offsetof(T,mMaskSampler),
        "Name of the mask sampler state to use for this LOD");
    type.Field<std::string>("TeamName",offsetof(T,mTeamName),"Name of the utility map to use for this LOD");
    type.Field<std::string>("TeamSampler",offsetof(T,mTeamSampler),
        "Name of the utility sampler state to use for this LOD");
    type.Field<std::string>("RampName",offsetof(T,mRampName),"Name of the ramp map to use for this LOD");
    type.Field<std::string>("RampSampler",offsetof(T,mRampSampler),
        "Name of the ramp sampler state to use for this LOD");
    type.Field<std::string>("DamageName",offsetof(T,mDamageName),"Name of the damage map to use for this LOD");
    type.Field<std::string>("DamageSampler",offsetof(T,mDamageSampler),
        "Name of the damage sampler state to use for this LOD");
    type.Field<std::string>("DetailName",offsetof(T,mDetailName),"Name of the detail map to use for this LOD");
    type.Field<std::string>("DetailSampler",offsetof(T,mDetailSampler),
        "Name of the detail sampler state to use for this LOD");
    type.Field<std::string>("EffectName",offsetof(T,mEffectName),"Name of the effect map to use for this LOD");
    type.Field<std::string>("EffectSampler",offsetof(T,mEffectSampler),
        "Name of the effect sampler state to use for this LOD");
    type.Field<std::string>("ShaderFile",offsetof(T,mShaderFile),"Name of the HLSL file to use for this LOD");
    type.Field<std::string>("ShaderPrefix",offsetof(T,mShaderPrefix),
        "Prefix of the shaders to use for this LOD");
    type.Field<std::string>("ShaderMacros",offsetof(T,mShaderMacros),
        "Comma delimited list of compile options for the shader");
    type.Field<std::string>("ShaderState",offsetof(T,mShaderState),
        "Name of render state preset to use with this shader");
}

void DefineSet(BlueprintType<RMaterialSetBlueprint>& type) { // 0x56c480
    using T=RMaterialSetBlueprint;
    type.Field<int>("Index",offsetof(T,mIndex),"Index of this material");
    type.Field<std::string>("Name",offsetof(T,mName),"Name of this material set");
    type.Field<std::vector<RMeshMaterialBlueprint>>("Materials",offsetof(T,mMaterials),"List of materials");
}

void DefineLOD(BlueprintType<RMeshBlueprintLOD>& type) { // 0x56c600
    using T=RMeshBlueprintLOD;
    type.Field<std::string>("MeshName",offsetof(T,mMeshName),"Name of mesh to use for this LOD");
    type.Field<float>("LODCutoff",offsetof(T,mLODCutoff),"Zoom level at which this guy starts fading out");
    type.Field<std::vector<RMaterialSetBlueprint>>("MaterialSets",offsetof(T,mMaterialSets),
        "List of materials");
}

void DefineMesh(BlueprintType<RMeshBlueprint>& type) { // 0x56c790
    using T=RMeshBlueprint;
    type.Base<RBlueprint>();
    type.Field<std::vector<RMeshBlueprintLOD>>("LODs",offsetof(T,mLODs),"List of LOD info");
    type.Field<float>("IconFadeInZoom",offsetof(T,mIconFadeInZoom),
        "Zoom level at which to start fading in the strategic icon");
    type.Field<bool>("ShowIconInStrategicMode",offsetof(T,mShowIconInStrategicMode),
        "If this is set to false, the strategic icon will not render when in strategic mode");
    type.Field<int>("SortOrder",offsetof(T,mSortOrder),"Sort order of mesh we render smallest to largest");
    type.Field<float>("UniformScale",offsetof(T,mUniformScale),"Uniform scale factor");
    type.Field<bool>("CastShadow",offsetof(T,mCastShadow),"This mesh can cast a shadow");
    type.Field<bool>("ReflectInWater",offsetof(T,mReflectInWater),"This mesh can reflect in the water");
    type.Field<bool>("ClippedByWater",offsetof(T,mClippedByWater),"This mesh is clipped by the water plane");
    type.Field<bool>("DrawAfterWater",offsetof(T,mDrawAfterWater),"This mesh draws after the water");
    type.Field<bool>("LODReduceImmune",offsetof(T,mLODReduceImmune),"This mesh is immune to LOD reduction");
}

#pragma clang diagnostic pop
} // namespace

void MESH_RegisterReflection() {
    BLUEPRINT_RegisterReflection();
    static BlueprintType<RMeshMaterialBlueprint> material(
        "RMeshMaterialBlueprint",".?AVRMeshMaterialBlueprint@Moho@@",DefineMaterial);
    static BlueprintType<RMaterialSetBlueprint> set(
        "RMaterialSetBlueprint",".?AVRMaterialSetBlueprint@Moho@@",DefineSet);
    static BlueprintType<RMeshBlueprintLOD> lod(
        "RMeshBlueprintLOD",".?AVRMeshBlueprintLOD@Moho@@",DefineLOD);
    static BlueprintType<RMeshBlueprint> mesh(
        "RMeshBlueprint",".?AVRMeshBlueprint@Moho@@",DefineMesh);
    gpg::RTYPE_RegisterVector<RMeshMaterialBlueprint>(
        ".?AV?$vector@VRMeshMaterialBlueprint@Moho@@"
        "V?$allocator@VRMeshMaterialBlueprint@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RMaterialSetBlueprint>(
        ".?AV?$vector@VRMaterialSetBlueprint@Moho@@"
        "V?$allocator@VRMaterialSetBlueprint@Moho@@@std@@@std@@");
    gpg::RTYPE_RegisterVector<RMeshBlueprintLOD>(
        ".?AV?$vector@VRMeshBlueprintLOD@Moho@@"
        "V?$allocator@VRMeshBlueprintLOD@Moho@@@std@@@std@@");
    RegisterBlueprintArchive<RMeshBlueprint,&RRuleGameRules::FindMesh>();      // 0x56d900 / 0x56d9f0
}

void RMeshMaterialBlueprint::PostLoad(const std::string& source,int ordinal,CVirtualFileSystem* fs) {
    mSetOrdinal=ordinal;                                                      // 0x56c950
    const char* sampler=ordinal ? "DefaultSampler" : "AnisotropicSampler";
    auto stem=source.substr(0,source.rfind('_'));
    auto texture=[&](std::string& path,const char* suffix) {
        if (path.empty()) Probe(path,stem+suffix,fs);
        else path=ResolveResourcePath(path.c_str(),source.c_str());
    };
    texture(mDiffuseName,"_diffuse");
    if (mDiffuseSampler.empty()) mDiffuseSampler=sampler;
    texture(mNormalName,"_normal");
    if (mNormalSampler.empty()) mNormalSampler=sampler;
    texture(mMaskName,"_mask");
    if (mMaskSampler.empty()) mMaskSampler="DefaultSampler";
    texture(mTeamName,"_team");
    if (mTeamSampler.empty()) mTeamSampler=sampler;
    texture(mRampName,"_ramps");
    if (mRampSampler.empty()) mRampSampler="RampSampler";

    // 0x56ce6d tests EffectName, but the automatic lookup writes +0x154
    // (DetailName). Explicit effects resolve back into EffectName itself.
    if (mEffectName.empty()) Probe(mDetailName,stem+"_effect",fs);
    else mEffectName=ResolveResourcePath(mEffectName.c_str(),source.c_str());
    if (mEffectSampler.empty()) mEffectSampler="DefaultSampler";
    if (mShaderFile.empty()) mShaderFile="/effects/unit.hlsl";
    else mShaderFile=ResolveResourcePath(mShaderFile.c_str(),"/effects/");
    if (mShaderPrefix.empty()) mShaderPrefix="Unit";
    if (mShaderState.empty()) mShaderState="DefaultState";
    if (mShaderMacros.empty()) mShaderMacros="ambient_lighting, glow, diffuse_lighting, "
        "specular_lighting, ambient_occlusion, environment_mapping";
}

void RMaterialSetBlueprint::PostLoad(const std::string& source,int ordinal,CVirtualFileSystem* fs) {
    mOrdinal=ordinal;                                                         // 0x56d0c0
    gpg::Sort(mMaterials.begin(),mMaterials.end(),[](const auto& a,const auto& b) {
        return a.mIndex<b.mIndex;                                             // 0x56d0a0
    });
    for (auto& material:mMaterials) material.PostLoad(source,ordinal,fs);
}

void RMeshBlueprintLOD::PostLoad(const std::string& source,int ordinal,bool immune,CVirtualFileSystem* fs) {
    mOrdinal=ordinal;                                                         // 0x56d180
    mLODReduceImmune=immune;
    gpg::Sort(mMaterialSets.begin(),mMaterialSets.end(),[](const auto& a,const auto& b) {
        return a.mIndex<b.mIndex;                                             // 0x56d160
    });
    for (std::size_t i=0;i<mMaterialSets.size();++i)
        mMaterialSets[i].PostLoad(source,int(i),fs);
    if (mMaterialSets.empty()) {
        // 0x56d2b6 uses the LOD ordinal for the implicit material set.
        RMaterialSetBlueprint fallback;
        fallback.mMaterials.emplace_back();
        fallback.PostLoad(source,ordinal,fs);
        mMaterialSets.push_back(std::move(fallback));
    }
    if (mMeshName.empty()) {
        std::string stem=source.substr(0,source.rfind('_'));
        std::string candidate=std::string(stem.c_str())+"_lod"+std::to_string(ordinal)+".scm";
        if (Exists(candidate,fs)) mMeshName=std::move(candidate);
    } else mMeshName=ResolveResourcePath(mMeshName.c_str(),source.c_str());
}

void RMeshBlueprint::PostLoad() { PostLoad(nullptr); }
void RMeshBlueprint::PostLoad(CVirtualFileSystem* fs) {                        // 0x56d7c0
    mSpec->ResolveName(mSource);
    mSpec->ResolveName(mBlueprintId);
    bool immune=mLODReduceImmune || mLODs.size()==1;
    for (std::size_t i=0;i<mLODs.size();++i)
        mLODs[i].PostLoad(mSource,int(i),immune,fs);
}
} // namespace Moho
