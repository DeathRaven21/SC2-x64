#include "UnitMesh.h"
#include "EntityMesh.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"

namespace Moho {
float UnitMeshScale(const Unit& unit) {
    return gpg::LoadX87(unit.GetUnitBlueprint()->mDisplay.mUniformScale);
}

void SetUnitMesh(Unit& unit,const RResId& id,RMeshBlueprint* fallback,bool resetPoses,
                 int setting,ResourceFactoryHost* host) {
    SetEntityMesh(unit,id,fallback,true,setting,host);
    if (!resetPoses) return;
    auto& poses=unit.mUnitVariable.mPoses;
    poses[1]=std::make_shared<CAniPose>(UnitMeshScale(unit),unit.mVariable.mScmResource);
    poses[1]->SetTransform(unit.GetTransform());
    poses[0]=poses[1];
    unit.mActor=std::make_unique<CAniActor>(poses[1],poses[0]);
}

void InitializeUnitPoses(Unit& unit) {
    auto& actor=*unit.mActor;
    actor.mPrevious->SetTransform(unit.GetTransform());
    actor.mPose->SetTransform(unit.GetTransform());
    unit.mUnitVariable.mPoses[0]=actor.mPrevious;                              // 0x67a700
    unit.mUnitVariable.mPoses[1]=actor.mPose;                                  // 0x67a6e0
    for (const auto& name:unit.GetUnitBlueprint()->mDisplay.mSimulationBones)
        actor.mPose->MarkAnimated(unit.FindBone(name.c_str()));
}
} // namespace Moho
