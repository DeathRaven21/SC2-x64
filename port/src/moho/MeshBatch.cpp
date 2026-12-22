#include "MeshBatch.h"
#include "MeshSettings.h"
#include "ScmBoneMap.h"
#include "gpg/Log.h"
#include "gpg/MeshFormatter.h"

namespace Moho::draw {
std::shared_ptr<MeshBatch> MeshBatch::Create(const Mesh::Level* level) {
    if (!level || !level->geometry) return {};
    auto* device=gpg::gal::Device::GetInstance();
    if (!device || !gpg::gal::MeshFormatter::CanInstance9()) return {};
    auto result=std::shared_ptr<MeshBatch>(new MeshBatch(*level));
    if (!result->Initialize(*level,*device)) return {};
    return result;
}

MeshBatch::MeshBatch(const Mesh::Level& level):geometry(level.geometry) {}
MeshBatch::~MeshBatch() { Reset(); }

bool MeshBatch::Initialize(const Mesh::Level& level,const gpg::gal::Device& device) {
    if (!geometry->Upload()) return false;
    if (level.primary && !level.primary->Upload()) return false;
    const auto& context=device.GetContext();
    const auto& header=geometry->Header();
    vertices=header.vertices;
    indices=header.indices;
    triangles=indices/3;
    usedBones=unsigned(geometry->UsedBones().size());
    unusedBones=header.bones-usedBones;
    if (!usedBones || !triangles) return false;
    skinnedLimit=72/usedBones;
    boneMap.resize(usedBones);
    MapUsedBones(*geometry,level.primary.get(),[this](std::size_t i,unsigned bone) {
        boneMap[i]=bone;
    });
    staticLimit=context.maxPrimitiveCount/triangles;
    if (std::int32_t(staticLimit)>=72) staticLimit=72;                        // 0x9ec949
    if (MeshSettings::showBoneWeights)
        gpg::LOG_Printf("SCM resource %s has a max weighted bone count of %d",
                        geometry->mName.c_str(),geometry->Influences());
    return true;
}
} // namespace Moho::draw
