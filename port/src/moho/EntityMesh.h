#pragma once
#include <memory>

namespace Moho {
class Entity;
class RResId;
class RMeshBlueprint;
class RScmResource;
struct ResourceFactoryHost;

std::shared_ptr<RScmResource> FirstMeshResource(const RMeshBlueprint&,ResourceFactoryHost&); // 0x760b60
void SetEntityMesh(Entity&,const RResId&,RMeshBlueprint* fallback,bool unused,int setting,
                   ResourceFactoryHost* host=nullptr);                        // 0x760cc0
void SetEntityDisplayFlag(Entity&,bool);                                       // 0x760f00
int EntitySetting1D8(const Entity&);                                           // 0x789450
bool EntityFlag2B4(const Entity&);                                             // 0x789460
} // namespace Moho
