#pragma once
#include "CommandFeedback.h"
#include "UnitQueue.h"
#include <map>

namespace Moho::draw {
class MeshRenderer;

// Client-local order feedback shares the world's material, depth and instance
// queues. The Lua owner retains the marker list, its age and the SCA controls.
class CommandMarkers {
    struct Model {
        UserMesh mesh;
        bool used=false;
    };
    std::map<unsigned,Model> models;
    std::map<std::pair<std::string,std::string>,RMeshBlueprintLOD> direct;
    std::vector<UnitQueue::Object> visible;
public:
    static RMeshMaterialBlueprint Material(const std::string& diffuse,
                                           const std::string& normal);         // 0x9db490
    void Prepare(const CommandFeedback&,ResourceFactoryHost&,const Camera&,
                 unsigned tick,float fraction,const UserMeshOptions& options={});
    // Append static blueprint actors owned by the player's UI mesh tree.
    // Their owner must keep them alive through this frame's submissions.
    void AppendStatic(MeshRenderer&,ResourceFactoryHost&,const Camera&,
                      unsigned frame,float fraction,const UserMeshOptions& options={});
    const auto& Visible() const { return visible; }
};
} // namespace Moho::draw
