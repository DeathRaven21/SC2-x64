#include "MeshInstance.h"
#include "MeshSettings.h"
#include "ScmFactory.h"

namespace Moho::draw {
std::unique_ptr<MeshInstance> MeshRenderer::Create(ResourceFactoryHost& resources,unsigned tick,
        unsigned primaryColor,unsigned secondaryColor,const RMeshBlueprint* blueprint,
        const gpg::Vector3& scale,bool animated,std::shared_ptr<UnitSurface> material) {
    if (!blueprint || blueprint->mLODs.empty()) return {};
    // Probe the first resource even on a cache hit. A missing primary model
    // prevents creation without invalidating instances already using it.
    auto first=GetScmResource(resources,blueprint->mLODs.front().mMeshName.c_str());
    if (!first) return {};
    auto mesh=meshes.Get(resources,{blueprint,std::move(material),animated});
    if (!mesh || mesh->Levels().empty() || !mesh->Levels().front()->geometry) return {};
    return std::unique_ptr<MeshInstance>(new MeshInstance(*this,std::move(mesh),tick,
        primaryColor,secondaryColor,scale,animated));
}

MeshInstance::MeshInstance(MeshRenderer& renderer,std::shared_ptr<Mesh> resource,unsigned tick,
                           unsigned primaryColor,unsigned secondaryColor,
                           const gpg::Vector3& scale,bool animated)
    : mesh(std::move(resource)) {
    const auto* blueprint=mesh->Blueprint();
    model.tick=tick;
    model.scale=scale.x;
    model.castShadow=blueprint && blueprint->mCastShadow;
    model.body=UserMesh::Body{scale,{},animated,blueprint};
    auto& body=*model.body;
    body.primaryColor=primaryColor;
    body.secondaryColor=secondaryColor;
    body.poseDirty=animated;
    body.stamp=tick;
    model.pose=CAniPose(scale.x,animated?mesh->Levels().front()->geometry:nullptr);
    model.palette.resize(animated?mesh->MaxBones():1,SkinMatrix{});
    model.manipulators.resize(1,{});

    entry.Attach(renderer.Tree(),this,0x800);
    if (!mesh->Levels().empty()) {
        float cutoff=mesh->Levels().back()->cutoff;
        if (cutoff>0) order=cutoff+MeshSettings::dissolve;
    }
    entry.SetOrder(order);
    Attach(renderer);
}
} // namespace Moho::draw
