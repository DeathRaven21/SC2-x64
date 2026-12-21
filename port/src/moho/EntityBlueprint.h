#pragma once
#include "BatchCache.h"
#include "Blueprint.h"
#include "CollisionPrimitive.h"
#include "ResourceId.h"
#include "SimulationCoords.h"
#include <array>
#include <vector>

namespace Moho {
class RUnitBlueprint;

class REntityBlueprint : public RBlueprint {
public:
    REntityBlueprint(const std::string& id,ISpec* spec) : RBlueprint(id,spec) {} // 0x55f190
    ~REntityBlueprint() override=default;                                       // 0x55f410
    void PostLoad() override;                                                  // 0x55f5e0
    void PostLoad(ResourceFactoryHost&,BatchTextureCache&);
    // RUnitBlueprint tests its +0x7b4 field in this slot (0x5a7620).
    virtual bool Query10() const { return false; }                             // 0x560bb0
    virtual RUnitBlueprint* AsUnit() { return nullptr; }                       // 0x560ba0

    std::vector<std::string> mCategories;
    std::string mScriptModule,mScriptClass;
    ECollisionShape mCollisionShape=COLSHAPE_Box;
    ECollisionTestType mCollisionTestType=COLLISIONTEST_None;
    float mSizeX=1,mSizeY=1,mSizeZ=1;
    float mAverageDensity=0.49f,mFallingDensity=0.49f;
    float mInertiaTensorX=0,mInertiaTensorY=0,mInertiaTensorZ=0;
    float mCollisionOffsetX=0,mCollisionOffsetY=0,mCollisionOffsetZ=0;
    SFootprint mFootprint{},mAltFootprint{};
    bool mLifeBarRender=false;
    float mLifeBarOffset=0,mLifeBarSize=1,mLifeBarHeight=0.1f;
    float mSelectionSizeX=1,mSelectionSizeY=1,mSelectionSizeZ=1;
    float mSelectionCenterOffsetX=0,mSelectionCenterOffsetY=0,mSelectionCenterOffsetZ=0;
    float mSelectionYOffset=0.5f;
    float mSelectionMeshScaleX=1,mSelectionMeshScaleY=1,mSelectionMeshScaleZ=1;
    float mSelectionMeshOffsetX=0,mSelectionMeshOffsetY=0,mSelectionMeshOffsetZ=0;
    float mSelectionMeshUseTopAmount=0,mSelectionThickness=0,mUseOOBTestZoom=0;
    float mCullVolumeScaleX=1,mCullVolumeScaleY=1,mCullVolumeScaleZ=1;
    RResId mStrategicIconName;
    std::uint8_t mStrategicIconSortPriority=0;
    std::array<BatchTextureCache::FilePtr,4> mStrategicIcons;

private:
    bool SetDefaults();
    void LoadIcons(ResourceFactoryHost&,BatchTextureCache&);
};

void ENTITY_RegisterBlueprintReflection();
} // namespace Moho
