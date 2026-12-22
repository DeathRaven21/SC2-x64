#include "GraphList.h"
#include "UICommandGraph.h"
#include "../gpg/FloatMath.h"

namespace Moho {
void CopyWaypoint(CommandWaypoint& dst,const CommandWaypoint& src) {
    dst=src;
    // Only the first position component passes through the x87. The
    // remaining two arrive via MOVSS and retain even signaling NaN bits.
    dst.position.x=gpg::LoadX87(src.position.x);
    dst.weight=gpg::LoadX87(src.weight);
    dst.tangent={gpg::LoadX87(src.tangent.x),gpg::LoadX87(src.tangent.y),gpg::LoadX87(src.tangent.z)};
    dst.source={gpg::LoadX87(src.source.x),gpg::LoadX87(src.source.y),gpg::LoadX87(src.source.z)};
    dst.size=gpg::LoadX87(src.size);
}
} // namespace Moho