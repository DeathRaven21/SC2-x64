#pragma once

namespace Moho {
class Unit;
class RResId;
class RMeshBlueprint;
struct ResourceFactoryHost;

float UnitMeshScale(const Unit&);                                              // 0x794ac0
void SetUnitMesh(Unit&,const RResId&,RMeshBlueprint* fallback,bool resetPoses,
                 int setting,ResourceFactoryHost* host=nullptr);               // 0x79f1c0
void InitializeUnitPoses(Unit&);                                              // 0x79646a..0x796634
} // namespace Moho
