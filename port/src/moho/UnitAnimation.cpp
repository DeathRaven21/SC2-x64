#include "UnitAnimation.h"
#include "Camera.h"
#include "CommandTaskActions.h"
#include "CostumeBlueprint.h"
#include "EntityOrnament.h"
#include "GameRules.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include "UnitMesh.h"
#include <stdexcept>

namespace Moho {
namespace {
UnitAnimationState& Animation(Unit& unit) {
    auto& state=unit.EnsureLifecycle().mAnimation;
    if (!state) state=std::make_unique<UnitAnimationState>();
    return *state;
}

void AddCategories(UnitCostumes& costumes,const REntityCostumeBlueprint& bp) { // 0x7affb0
    costumes.mCategories.insert(bp.mCostumeCategories.begin(),bp.mCostumeCategories.end());
}

void AddOrnaments(UnitCostumes& costumes,const REntityCostumeBlueprint& bp) { // 0x7afdb0
    auto& unit=costumes.mUnit;
    for (auto& decor:bp.mOrnaments) {
        auto* mesh=unit.mSim->mRules->FindMesh(RResId(decor.mOrnamentMesh.c_str()));
        if (!mesh) continue;
        int bone=unit.FindBone(decor.mBoneName.c_str());
        auto id=AddOrnament(unit,mesh,bone,decor.mScale);
        if (id==~0u) continue;
        OffsetOrnament(unit,id,decor.mOffset);
        auto axes=OrnamentAxes(decor.mYaw,decor.mPitch,decor.mRoll);
        RotateOrnament(unit,id,draw::RotationFromMatrix(axes));
        costumes.mOrnaments.push_back(id);
    }
    AddCategories(costumes,bp);
}
} // namespace

void ApplyCostumes(UnitCostumes& costumes,ResourceFactoryHost* host) {
    auto& unit=costumes.mUnit;
    costumes.mCategories.clear();
    SetUnitMesh(unit,RResId(""),nullptr,true,1,host);
    for (unsigned id:costumes.mOrnaments) RemoveOrnament(unit,id);
    costumes.mOrnaments.clear();
    if (auto* mesh=costumes.MeshSource()) {                                   // 0x7afd10
        SetUnitMesh(unit,RResId(mesh->mEntityMesh.c_str()),nullptr,true,1,host);
        AddCategories(costumes,*mesh);
    }
    for (auto* bp:costumes.mLayers[costumes.ActiveLayer()]) AddOrnaments(costumes,*bp);
    for (auto& category:costumes.mDefaultCategories) {
        if (!costumes.HasCategory(category))
            if (auto* bp=costumes.FindDefault(category)) AddOrnaments(costumes,*bp);
    }
}

void RefreshUnitCostume(Unit& unit,ResourceFactoryHost* host) {
    if (!unit.mCostumes) return;
    ApplyCostumes(*unit.mCostumes,host);
    auto& state=Animation(unit);
    if (state.player.Get()) return;
    state.player.Set(new CAnimationManipulator(unit,*unit.mActor,*unit.mSim));
    if (unit.mUnitAnimation) unit.mUnitAnimation->mPlayer.Set(state.player.Get());
}

void CommandTaskActions::RefreshCostume(Unit& unit) { RefreshUnitCostume(unit); }

void InitializeUnitAnimation(Unit& unit,ResourceFactoryHost* host) {
    auto& bp=*unit.GetUnitBlueprint();
    if (!bp.mAnimTree.mAnimTreeStates.empty()) {
        if (!unit.mActor) throw std::logic_error("unit animation requires an actor");
        auto& state=Animation(unit);
        state.player.Set(new CAnimationManipulator(unit,*unit.mActor,*unit.mSim));
        state.map=std::make_unique<UnitAnimationMap>(&unit);                  // 0x7a2590
        unit.mAnimationMap=state.map.get();
        state.tree=std::make_unique<CAnimTree>();
        unit.mUnitAnimation=state.tree.get();
        state.tree->Initialize(bp.mAnimTree,state.player.Get(),*state.map,host);
    }
    if (bp.mCostume.mEnabled) {
        auto& state=Animation(unit);
        state.costumes=std::make_unique<UnitCostumes>(unit);
        unit.mCostumes=state.costumes.get();
        state.costumes->Initialize(bp.mCostume.mDefaultSets,bp.mCostume.mRequiredCostumeCategories);
        RefreshUnitCostume(unit,host);
    }
}
} // namespace Moho
