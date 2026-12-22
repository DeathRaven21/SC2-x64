#include "SteamAvatar.h"
#include "FrontendPlayer.h"
#include <climits>

namespace Moho {
bool SteamAvatarSource::Load(const FrontendPlayer& player,Id id,gpg::MemBuffer<char>& out,
                             unsigned& width,unsigned& height) const {
    if (!player.platform || !avatar || !dimensions || !rgba) return false;
    const int handle=avatar(id,1);
    // The PC path uses the returned dimensions even when the size call
    // reports failure. Only the final pixel transfer determines success.
    dimensions(handle,width,height);
    if (width && height>(INT_MAX/4u)/width) return false;
    const unsigned bytes=4u*width*height;
    out=gpg::AllocMemBuffer(bytes);
    return rgba(handle,out.mBegin,static_cast<int>(bytes));
}
} // namespace Moho
