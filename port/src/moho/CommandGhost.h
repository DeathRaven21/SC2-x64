#pragma once
#include "UICommandGraph.h"

namespace Moho {
struct ID3DDeviceResources;
struct ResourceFactoryHost;
class ShaderPrograms;
namespace draw { class MeshRenderer; }

struct CommandGhostResources {
    ResourceFactoryHost& host;
    draw::MeshRenderer& meshes;
    ID3DDeviceResources& textures;
    ShaderPrograms& shaders;
};

// Only a dragged mobile build emits a footprint. Stationary previews still
// follow the current command target each time the graph is drawn.
struct CommandFootprint {
    const RUnitBlueprint* unit=nullptr;
    gpg::Vector3 position{};
    unsigned color=0;
};

void CreateCommandGhost(CommandWaypoint&,RRuleGameRules&,CommandGhostResources&,unsigned tick); // 0xa26e00
CommandFootprint MoveCommandGhost(CommandWaypoint&,const UserEntityMap&,unsigned tick);          // 0xa28b50
} // namespace Moho
