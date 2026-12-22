#include "TerrainRnm.h"
#include "AniLuaInternal.h"
#include "Disk.h"
#include "Path.h"
#include "SceneRenderer.h"
#include "TerrainSurface.h"

namespace Moho {
namespace {
void ReplaceSlice(const TerrainRnmSession& session,const std::string& path,
                  TerrainSurface::Texture& texture,const std::string& from,
                  const std::string& to) {                                   // 0xa18b70
    auto name=PATH_FileName(path.c_str(),false);
    auto pos=name.find(from);
    if (pos==std::string::npos) return;
    name.replace(pos,from.size(),to);
    auto replacement=PATH_Directory(path.c_str(),true)+name;
    if (session.files->Resolve(replacement.c_str()).empty()) return;
    // The old reference is dropped before requesting the new texture.
    texture.reset();
    texture=session.resources->LoadTexture(replacement.c_str(),nullptr,true);
    if (texture) texture->GetTexture();
}

void ChangeMaterial(const TerrainRnmSession& session,const TerrainMaterial& material,
                    TerrainSurface& surface,const std::string& from,const std::string& to) {
    if (!material.textures[10]) return;                                       // 0xa16a70
    for (unsigned i=0;i<3;++i)
        ReplaceSlice(session,material.RnmSlice(i),surface.textures[TerrainPass::RNMSlice0+i],from,to);
}

TerrainRnmSession Current(TerrainRnmSession& session) { return session; }
TerrainRnmSession Current(draw::SceneRenderer& scene) {
    if (!scene.player || !scene.environment) return {};
    auto& world=*scene.environment;
    return {&world.mesh,&world.data,DISK_GetFileSystem(),&scene.Resources()};
}

template<class Host> int ChangeSet(lua_State* L) {                           // 0xab33e0
    auto session=Current(*static_cast<Host*>(LuaBindingContext(L)));
    if (!session.mesh) return 0;
    const char* from=LuaArgument(L,1).ToString();
    const char* to=LuaArgument(L,2).ToString();
    if (!from || !to) throw LuaRuntimeError("expected terrain RNM set names");
    session.Change(from,to);
    return 0;
}

template<class Host> const LuaBinding change{
    "ChangeTerrainRNMSet","Changes the RNM set used for terrain rendering",
    ani_lua::Invoke<ChangeSet<Host>>};                                         // 0xab3370
} // namespace

void TerrainRnmSession::Change(const std::string& from,const std::string& to) const {
    if (!mesh || !render || !files || !resources) return;
    const auto& chunks=mesh->Chunks();
    if (chunks.size()!=render->surfaces.size()) return;
    for (std::size_t i=0;i<chunks.size();++i)
        ChangeMaterial(*this,chunks[i].material,render->surfaces[i],from,to);
}

TerrainRnmLuaBindings::TerrainRnmLuaBindings(LuaInitGroups& groups,draw::SceneRenderer& scene)
    : binding(groups.user,change<draw::SceneRenderer>,"<global>",nullptr,&scene) {}
TerrainRnmLuaBindings::TerrainRnmLuaBindings(LuaInitGroups& groups,TerrainRnmSession& session)
    : binding(groups.user,change<TerrainRnmSession>,"<global>",nullptr,&session) {}
} // namespace Moho
