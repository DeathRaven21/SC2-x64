#pragma once
#include "ProjectileTrails.h"

namespace Moho {
class UserOrderContext;
namespace draw {

class ProjectileIcons {
    float phase=0;                                                           // 0x18ca5e8
    unsigned Glow(float elapsed,const ProjectileIndicatorSettings&);
public:
    float GlowTime() const { return phase; }
    unsigned Draw(ProjectileIndicatorTarget&,UserFrameReceiver&,const UserOrderContext&,
                  const Camera&,float distance,float fraction,float elapsed,
                  const ProjectileIndicatorSettings& settings=defaultProjectileIndicators); // 0xa66200
};
} // namespace draw
} // namespace Moho
