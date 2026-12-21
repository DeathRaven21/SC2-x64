#include "EntityBlueprint.h"
#include "BlueprintType.h"
#include "CoordsReflect.h"
#include "Path.h"
#include "ResourceManager.h"
#include "gpg/Log.h"
#include "gpg/RVectorType.h"
#include <cmath>

namespace Moho {
namespace {
// FRNDINT, conditional +1, FISTP and low byte. Invalid conversions to an
// x87 signed integer return 0x80000000, whose low byte is zero.
std::uint8_t Extent(float x) {
    if (!(x>=-0x1p31f && x<0x1p31f)) return 0;
    return std::uint8_t(int(std::ceil(x)));
}

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
void DefineEntity(BlueprintType<REntityBlueprint>& type) {                  // 0x55fd00 / 0x55fde0
    using T=REntityBlueprint;
    type.Base<RBlueprint>();
    type.Field<std::vector<std::string>>("Categories",offsetof(T,mCategories),
        "Named categories that this entity belongs to");
    type.Field<std::string>("ScriptModule",offsetof(T,mScriptModule),"Module defining entity's class.");
    type.Field<std::string>("ScriptClass",offsetof(T,mScriptClass),"Name of entity's class.");
    type.Field<ECollisionShape>("CollisionShape",offsetof(T,mCollisionShape),
        "Shape to use for collision db, 'None' for no collision.");
    type.Field<ECollisionTestType>("CollisionTestType",offsetof(T,mCollisionTestType),
        "Type of collision test to use for this entity");
    type.Field<float>("SizeX",offsetof(T,mSizeX),"Unit size X");
    type.Field<float>("SizeY",offsetof(T,mSizeY),"Unit size Y");
    type.Field<float>("SizeZ",offsetof(T,mSizeZ),"Unit size Z");
    type.Field<float>("AverageDensity",offsetof(T,mAverageDensity),
        "Unit average density in tons / m^3. (Default is 0.49)");
    type.Field<float>("FallingDensity",offsetof(T,mFallingDensity),
        "Unit average density in tons / m^3. (Default is 0.49). Used for falling.");
    type.Field<float>("InertiaTensorX",offsetof(T,mInertiaTensorX),"Component X,X of inertia tensor");
    type.Field<float>("InertiaTensorY",offsetof(T,mInertiaTensorY),"Component Y,Y of inertia tensor");
    type.Field<float>("InertiaTensorZ",offsetof(T,mInertiaTensorZ),"Component Z,Z of inertia tensor");
    type.Field<float>("CollisionOffsetX",offsetof(T,mCollisionOffsetX),
        "Offset collision by this much on the X Axis");
    type.Field<float>("CollisionOffsetY",offsetof(T,mCollisionOffsetY),
        "Offset collision by this much on the Y Axis");
    type.Field<float>("CollisionOffsetZ",offsetof(T,mCollisionOffsetZ),
        "Offset collision by this much on the Z Axis");
    type.Field<SFootprint>("Footprint",offsetof(T,mFootprint),"Unit footprint");
    type.Field<SFootprint>("AltFootprint",offsetof(T,mAltFootprint),"Alternate Unit footprint");
    type.Field<RResId>("StrategicIconName",offsetof(T,mStrategicIconName),
        "Name of strategic icon to use for this unit");
    type.Field<bool>("LifeBarRender",offsetof(T,mLifeBarRender),"Should render life bar or not.");
    type.Field<float>("LifeBarOffset",offsetof(T,mLifeBarOffset),"Vertical offset from unit for lifebar.");
    type.Field<float>("LifeBarSize",offsetof(T,mLifeBarSize),"size of lifebar in OGrids.");
    type.Field<float>("LifeBarHeight",offsetof(T,mLifeBarHeight),"height of lifebar in OGrids.");
    type.Field<float>("SelectionSizeX",offsetof(T,mSelectionSizeX),"X Size of selection box");
    type.Field<float>("SelectionSizeY",offsetof(T,mSelectionSizeY),"Y Size of selection box");
    type.Field<float>("SelectionSizeZ",offsetof(T,mSelectionSizeZ),"Z Size of selection box");
    type.Field<float>("SelectionCenterOffsetX",offsetof(T,mSelectionCenterOffsetX),
        "X center offset of selection box");
    type.Field<float>("SelectionCenterOffsetY",offsetof(T,mSelectionCenterOffsetY),
        "Y center offset of selection box");
    type.Field<float>("SelectionCenterOffsetZ",offsetof(T,mSelectionCenterOffsetZ),
        "Z center offset of selection box");
    type.Field<float>("SelectionYOffset",offsetof(T,mSelectionYOffset),
        "How far to reduce top of collision box for selection (default 0.5 (half))");
    type.Field<float>("SelectionMeshScaleX",offsetof(T,mSelectionMeshScaleX),
        "Scale the mesh on the X axis by this much when we perform our mouse over entity test");
    type.Field<float>("SelectionMeshScaleY",offsetof(T,mSelectionMeshScaleY),
        "Scale the mesh on the Y axis by this much when we perform our mouse over entity test");
    type.Field<float>("SelectionMeshScaleZ",offsetof(T,mSelectionMeshScaleZ),
        "Scale the mesh on the Z axis by this much when we perform our mouse over entity test");
    type.Field<float>("SelectionMeshOffsetX",offsetof(T,mSelectionMeshOffsetX),
        "Offset the mesh on the X axis by this much when we perform our mouse over entity test");
    type.Field<float>("SelectionMeshOffsetY",offsetof(T,mSelectionMeshOffsetY),
        "Offset the mesh on the Y axis by this much when we perform our mouse over entity test");
    type.Field<float>("SelectionMeshOffsetZ",offsetof(T,mSelectionMeshOffsetZ),
        "Offset the mesh on the Z axis by this much when we perform our mouse over entity test");
    type.Field<float>("SelectionMeshUseTopAmount",offsetof(T,mSelectionMeshUseTopAmount),
        "Use this much of the top portion of our mesh for intersection test. Useful for naval stuctures that go deep into water");
    type.Field<float>("SelectionThickness",offsetof(T,mSelectionThickness),
        "Use this to modify the thickness of the rendered selection indicator for the unit");
    type.Field<float>("UseOOBTestZoom",offsetof(T,mUseOOBTestZoom),
        "Use OOB hit test for this unit when camera is below this zoom level");
    type.Field<float>("CullVolumeScaleX",offsetof(T,mCullVolumeScaleX),
        "Scale the mesh on the X axis by this much when we perform our cull vs view frustum test");
    type.Field<float>("CullVolumeScaleY",offsetof(T,mCullVolumeScaleY),
        "Scale the mesh on the Y axis by this much when we perform our cull vs view frustum test");
    type.Field<float>("CullVolumeScaleZ",offsetof(T,mCullVolumeScaleZ),
        "Scale the mesh on the Z axis by this much when we perform our cull vs view frustum test");
    type.Field<std::uint8_t>("StrategicIconSortPriority",offsetof(T,mStrategicIconSortPriority),
        "0 renders on top, 255 on bottom");
}
#pragma clang diagnostic pop
} // namespace

void ENTITY_RegisterBlueprintReflection() {
    BLUEPRINT_RegisterReflection();
    COLLISION_RegisterReflection();
    COORDS_RegisterReflection();
    RegisterResourceId();
    gpg::RTYPE_RegisterStringVector();
    static BlueprintType<REntityBlueprint> type(
        "REntityBlueprint",".?AVREntityBlueprint@Moho@@",DefineEntity);       // 0x55fca0
}

bool REntityBlueprint::SetDefaults() {
    for (auto* footprint:{&mFootprint,&mAltFootprint}) {
        if (!footprint->mSizeX) footprint->mSizeX=Extent(mSizeX);
        if (!footprint->mSizeZ) footprint->mSizeZ=Extent(mSizeZ);
    }
    if (mInertiaTensorY*mInertiaTensorZ*mInertiaTensorX==0) {
        const float z=mSizeZ*mSizeZ,y=mSizeY*mSizeY,x=mSizeX*mSizeX;
        mInertiaTensorX=(z+y)*(1.f/12.f);
        mInertiaTensorY=(z+x)*(1.f/12.f);
        mInertiaTensorZ=(y+x)*(1.f/12.f);
    }
    return !mStrategicIconName.mName.empty() && !PATH_IsAbsolute(mStrategicIconName.mName.c_str());
}

void REntityBlueprint::LoadIcons(ResourceFactoryHost& host,BatchTextureCache& cache) {
    std::string root="/textures/ui/common/game/strategicicons/";
    root+=mStrategicIconName.mName.c_str();
    static constexpr const char* suffix[]{"_rest.dds","_selected.dds","_over.dds","_selectedover.dds"};
    static constexpr const char* labels[]{"'rest'","'selected'","'over'","'selected over'"};
    for (unsigned i=0;i<mStrategicIcons.size();++i) {                          // 0x55f0e0
        auto path=root+suffix[i];
        auto data=cache.File(host,path.c_str(),0);
        if (!data) gpg::LOG_Printf("Failed to load %s icon %s",labels[i],path.c_str());
        mStrategicIcons[i]=std::move(data);
    }
}

void REntityBlueprint::PostLoad() {
    if (SetDefaults()) LoadIcons(ResourceManager::Get(),BatchTextureCache::Get());
}

void REntityBlueprint::PostLoad(ResourceFactoryHost& host,BatchTextureCache& cache) {
    if (SetDefaults()) LoadIcons(host,cache);
}
} // namespace Moho
