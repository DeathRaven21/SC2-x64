#include "CommandGhost.h"
#include "GameRules.h"
#include "MeshInstance.h"
#include "ShaderPrograms.h"
#include "UnitBlueprint.h"

namespace Moho {
void PlaceCommandGhost(draw::MeshInstance& actor,gpg::Vector3 p,unsigned tick) {
    auto& model=actor.model;
    auto& body=*model.body;
    auto& levels=actor.Resource()->Levels();
    if (levels.empty() || !levels.front()->geometry) return;
    if (!body.motion) body.motion.emplace();
    VTransform at{{1,0,0,0},p};
    body.motion->SetTransforms(tick,at,at,*levels.front()->geometry,body.axes,{1,1,1},&actor.entry);
    model.transform=at;
}

RMeshMaterialBlueprint CommandGhostStyle(const RMeshBlueprint& mesh) {
    RMeshMaterialBlueprint style;
    if (!mesh.mLODs.empty() && !mesh.mLODs.front().mMaterialSets.empty() &&
        !mesh.mLODs.front().mMaterialSets.front().mMaterials.empty())
        style.mNormalName=mesh.mLODs.front().mMaterialSets.front().mMaterials.front().mNormalName;
    style.mDiffuseSampler=style.mNormalSampler="DefaultSampler";
    style.mShaderFile="/effects/unit.hlsl";
    style.mShaderPrefix="Unit";
    style.mShaderMacros="EDGE_HIGHLIGHT";
    style.mShaderState="AlphaBlendState";
    return style;
}

void CreateCommandGhost(CommandWaypoint& node,RRuleGameRules& rules,CommandGhostResources& r,unsigned tick) {
    auto* command=node.command.Get();
    if (node.ghost || !command || command->Type()!=UNITCOMMAND_BuildMobile) return;
    auto* bp=command->mConstant.mBlueprint;
    auto* unit=bp?bp->AsUnit():nullptr;
    if (!unit) return;
    auto* mesh=rules.FindMesh(unit->mDisplay.mMeshBlueprint);
    if (!mesh || mesh->mLODs.empty()) return;
    auto& sets=mesh->mLODs.front().mMaterialSets;
    if (sets.empty() || sets.front().mMaterials.empty()) return;

    auto style=CommandGhostStyle(*mesh);
    auto material=std::make_shared<MeshMaterial>();
    material->Prepare(style,r.textures,r.shaders);
    auto scale=unit->mDisplay.mUniformScale;
    node.ghost=r.meshes.Create(r.host,tick,0xff00ff00u,~0u,mesh,{scale,scale,scale},false,material); // 0xa2f5d0
    if (!node.ghost) return;
    auto& body=*node.ghost->model.body;
    body.primaryColor=0xd800d800u;
    body.secondaryColor=~0u;
    PlaceCommandGhost(*node.ghost,node.Position(),tick);
}

CommandFootprint MoveCommandGhost(CommandWaypoint& node,const UserEntityMap& entities,unsigned tick) {
    auto* command=node.command.Get();
    if (!node.ghost || !command) return {};
    if (!node.dragging) {
        PlaceCommandGhost(*node.ghost,command->Target(entities).Position(),tick);
        return {};
    }
    auto* bp=command->mConstant.mBlueprint;
    auto* unit=bp?bp->AsUnit():nullptr;
    if (!unit) return {};
    auto p=node.Position();
    PlaceCommandGhost(*node.ghost,p,tick);
    return {unit,p,node.valid?0xd800d800u:0xd8d80000u};
}
} // namespace Moho
