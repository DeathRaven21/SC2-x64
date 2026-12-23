#include "MeshInstance.h"
#include "MeshSettings.h"
#include "ScmFactory.h"

namespace Moho::draw {
std::unique_ptr<MeshInstance> MeshRenderer::Create(ResourceFactoryHost& resources,unsigned tick,
        unsigned primaryColor,unsigned secondaryColor,const RMeshBlueprint* blueprint,
        const gpg::Vector3& scale,bool animated,MeshMaterialPtr material) {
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

std::unique_ptr<MeshInstance> MeshRenderer::Create(unsigned tick,unsigned primaryColor,
        const gpg::Vector3& scale,bool animated,float cutoff,
        std::shared_ptr<RScmResource> geometry,MeshMaterialPtr material) {
    if (!geometry) return {};
    // A model supplied directly has no cache key and owns one private LOD.
    auto mesh=std::make_shared<Mesh>(std::move(geometry),material.get(),cutoff);
    return std::unique_ptr<MeshInstance>(new MeshInstance(*this,std::move(mesh),tick,
        primaryColor,0xffffffffu,scale,animated));
}

bool MeshInstance::SampleStatic(unsigned frame,float fraction) {
    const auto& levels=mesh->Levels();
    if (levels.empty() || !model.body || model.body->animated) return false;
    auto& source=levels.front()->geometry;
    auto& motion=model.body->motion;
    model.tick=frame;
    model.fraction=fraction;
    if (!motion || !source || !motion->Update(frame,fraction,*source,model.Scale(),false)) return false;
    model.transform=motion->Transform();
    return true;
}

UserModelBounds MeshInstance::Bounds() const {
    // A newly attached actor owns its model through the shared mesh before
    // camera selection has populated the per-view geometry.
    const auto& levels=mesh->Levels();
    auto* source=levels.empty() ? nullptr : levels.front()->geometry.get();
    return SampleModelBounds(model,source);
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
