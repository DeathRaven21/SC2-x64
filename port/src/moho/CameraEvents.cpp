#include "CameraEvents.h"
#include "CameraImpl.h"
#include "SimFrame.h"

namespace Moho {

void FollowProjectile(CameraImpl& camera,const UserEntityMap& entities,
                      const ProjectileCameraFollow& event) {
    auto* launcher=camera.TrackedEntity();
    if (!launcher || launcher->mId.value!=event.launcher.value) return;
    auto it=entities.find(event.projectile.value);
    if (it==entities.end() || !it->second) return;
    auto& state=camera.tracking;
    // Keep the cursor at the new element. Its successor is the launcher,
    // which becomes current again once the projectile expires and delay runs out.
    state.subjects.emplace(state.subjects.begin()+state.current,it->second);
    state.delay=event.timeout;
}

void ApplyCameraEvents(CameraImpl& camera,const UserEntityMap& entities,const SimFrame& frame) {
    camera.shake.Apply(frame);
    for (const auto& event:frame.mProjectileCameras) FollowProjectile(camera,entities,event);
}
} // namespace Moho
