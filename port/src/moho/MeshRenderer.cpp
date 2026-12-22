#include "MeshRenderer.h"
#include "Disk.h"
#include "Path.h"

namespace Moho::draw {
namespace {
// A cooked variant can satisfy the lookup, but the material retains the
// original virtual name so the loader can apply its own resolution rules.
std::string TexturePath(CVirtualFileSystem& files,const std::string& path,
                        const char* fallback) {                               // 0x9e2b80
    if (!files.Resolve(path.c_str()).empty()) return path;
    const char* suffix=PATH_Extension(path.c_str());
    std::string extension="win.";                                             // 0x1088820
    extension+=suffix?suffix:"dds";
    auto cooked=PATH_ChangeExtension(path.c_str(),extension.c_str());
    return files.Resolve(cooked.c_str()).empty()?fallback:path;
}
} // namespace

void MeshRenderer::SetLighting(CVirtualFileSystem& files,const LightPaths& names) {
    constexpr const char* fallback[]{
        "/textures/environment/DefaultEnvCube.dds",
        "/textures/lights/Default_Light_Ramp.dds",
        "/textures/environment/DefaultPcloud.dds",
        "/textures/environment/DefaultPcloud.dds"
    };
    for (std::size_t i=0;i<lighting.size();++i)
        lighting[i]=TexturePath(files,names[i],fallback[i]);
}

MeshRenderer& MeshRenderer::Get() {
    static MeshRenderer singleton;                                             // 0x10baa30
    return singleton;
}

MeshRenderer::~MeshRenderer() {
    ReleaseStreams();
    owners.Unlink();
}

void MeshRenderer::ResetOwners(bool release) {
    for (auto* node=owners.mNext;node!=&owners;node=node->mNext)
        static_cast<Owner*>(node)->ResetStreams(release);
    for (auto& pass:passes) pass.entries.clear();
}

void MeshRenderer::ReleaseStreams() { ResetOwners(true); }

void MeshRenderer::Reset(bool full) {
    ResetOwners(full);
    if (full) owners.Unlink();
}
} // namespace Moho::draw
