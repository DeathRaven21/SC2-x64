#include "CommandMarkers.h"
#include "DrawCull.h"
#include "UserModelView.h"

namespace Moho::draw {
RMeshMaterialBlueprint CommandMarkers::Material(const std::string& diffuse,const std::string& normal) {
    RMeshMaterialBlueprint result;
    result.mDiffuseName=diffuse;
    result.mNormalName=normal;
    result.mDiffuseSampler=result.mNormalSampler="DefaultSampler";
    result.mShaderFile="/effects/unit.hlsl";
    result.mShaderPrefix="Unit";
    result.mShaderState="DefaultState";
    return result;
}

void CommandMarkers::Prepare(const CommandFeedback& feedback,ResourceFactoryHost& resources,
                             const Camera& camera,unsigned tick,float fraction,
                             const UserMeshOptions& options) {
    visible.clear();
    for (auto& [id,model]:models) model.used=false;
    for (auto& marker:feedback.Markers()) {
        if (!marker.mesh) continue;
        auto& model=models[marker.id];
        model.used=true;
        auto& mesh=model.mesh;
        if (!mesh.body) {
            float s=marker.scale;
            mesh.scale=s;
            mesh.castShadow=false;
            mesh.body=UserMesh::Body{{s,s,s},marker.mesh,marker.animated,marker.visual};
            if (marker.animated) mesh.pose=CAniPose(s,marker.mesh);
        }
        mesh.transform.position=marker.position;
        mesh.tick=tick;
        mesh.fraction=fraction;
        if (!draw::Visible(camera.world,SampleModelBounds(mesh).box)) continue;
        if (marker.visual) {
            if (!mesh.SelectGeometry(*marker.visual,marker.mesh,0,resources,camera,options)) continue;
            if (marker.animated) {
                // Both interpolation endpoints use the bind pose. The local
                // render pose has a looping user animation starting at issue.
                auto& pose=marker.pose?*marker.pose:mesh.pose;
                pose.SetTransform(mesh.transform);
                if (marker.pose) {
                    pose.BuildInterpolation(mesh.pose,mesh.pose);
                    pose.Interpolate(fraction,mesh.pose,mesh.pose,int(marker.mesh->Header().bones),
                                     tick,options.animationCamera);
                } else pose.ResetBones();
                mesh.UpdatePalette(pose);
            }
        } else {
            // Explicit mesh/texture pairs have one material and no blueprint.
            auto [it,created]=direct.try_emplace({marker.mesh->mName,marker.texture});
            if (created) {
                it->second.mMeshName=marker.mesh->mName;
                it->second.mMaterialSets.emplace_back().mMaterials.push_back(Material(marker.texture,{}));
            }
            if (!mesh.SelectGeometry(it->second,marker.mesh)) continue;
        }
        visible.push_back({&mesh,marker.visual,marker.animated});
    }
    for (auto it=models.begin();it!=models.end();)
        if (!it->second.used) it=models.erase(it);
        else ++it;
}
} // namespace Moho::draw
