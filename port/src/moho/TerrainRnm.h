#pragma once
#include "LuaBinder.h"
#include <string>

namespace Moho {
class TerrainMesh;
struct TerrainRenderData;
struct ID3DDeviceResources;
struct CVirtualFileSystem;
namespace draw { struct SceneRenderer; }

// The terrain and surface arrays belong to the current map. Resolve them at
// the time of the UI call so replacing or detaching a map is observable.
struct TerrainRnmSession {
    const TerrainMesh* mesh=nullptr;
    TerrainRenderData* render=nullptr;
    CVirtualFileSystem* files=nullptr;
    ID3DDeviceResources* resources=nullptr;
    void Change(const std::string& from,const std::string& to) const;          // 0xa13930
};

class TerrainRnmLuaBindings {
public:
    TerrainRnmLuaBindings(LuaInitGroups&,draw::SceneRenderer&);
    TerrainRnmLuaBindings(LuaInitGroups&,TerrainRnmSession&);
private:
    CScrLuaBinder binding;
};
} // namespace Moho
