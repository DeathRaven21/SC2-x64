#include "WldTerrainTexture.h"
#include "WldTerrainState.h"

namespace Moho {
void CWldTerrainRes::SetEnvironment(ID3DDeviceResources& resources,const std::string& name,
                                    const std::string& texture) {
    auto sheet=resources.LoadTexture(texture.c_str(),nullptr,true);
    auto& table=mState->textures;
    auto it=table.lower_bound(name);                                            // 0xa98520
    if (it==table.end() || it->first!=name) {
        detail::CheckEnvironmentCount(table.size());
        it=table.try_emplace(it,name);
    }
    it->second.first=texture;
    it->second.second=std::move(sheet);
}

void CWldTerrainRes::RemoveEnvironment(const std::string& name) {
    auto& table=mState->textures;
    auto it=table.find(name);
    if (it!=table.end()) table.erase(it);
}

std::shared_ptr<ID3DTextureSheet> CWldTerrainRes::Environment(const std::string& name) const {
    const auto& table=mState->textures;
    auto it=table.find(name);
    if (it==table.end()) it=table.find("<default>");
    // Maps under construction can have no fallback entry yet.
    return it==table.end()?nullptr:it->second.second;
}

void CWldTerrainRes::ListEnvironments(EnvironmentNames& out) const {
    out.clear();
    for (auto& [name,value]:mState->textures)
        detail::InsertEnvironment(out,out.size(),{name,value.first});
}

void CWldTerrainRes::ClearEnvironments() { mState->textures.clear(); }
} // namespace Moho
