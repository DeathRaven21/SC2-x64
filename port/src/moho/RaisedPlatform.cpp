#include "RaisedPlatform.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
float RaisedPlatformHeight(const Unit* platform,gpg::Vector3 position) {
    if (!platform || platform->IsDead()) return 0;
    auto* bp=platform->GetUnitBlueprint();
    if (!bp) return 0;
    const auto& data=bp->mPhysics.mRaisedPlatforms;
    const auto& origin=platform->GetPosition();
    // Each rectangle stores four (x,z,height) corners. The original adds
    // only the platform's horizontal coordinates and takes the first hit.
    for (std::size_t i=0;i+12<=data.size();i+=12) {
        const float* v=data.data()+i;
        float x0=v[0]+origin.x,z0=v[1]+origin.z;
        if (position.x>v[9]+origin.x || x0>position.x ||
            position.z>v[10]+origin.z || z0>position.z) continue;
        float x=(position.x-x0)/((v[3]+origin.x)-x0);
        float z=(position.z-z0)/((v[7]+origin.z)-z0);
        float a=(v[8]-v[2])*z+v[2];
        float b=(v[11]-v[5])*z+v[5];
        return x*(b-a)+a;
    }
    return 0;
}
} // namespace Moho
