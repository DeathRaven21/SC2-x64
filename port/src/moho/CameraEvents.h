#pragma once
#include "UserCommand.h"

namespace Moho {
class CameraImpl;
struct SimFrame;
struct ProjectileCameraFollow;

void FollowProjectile(CameraImpl&,const UserEntityMap&,const ProjectileCameraFollow&); // 0x9bb1a0
// Apply after visible entities from this frame have joined the player scene.
void ApplyCameraEvents(CameraImpl&,const UserEntityMap&,const SimFrame&);
} // namespace Moho
