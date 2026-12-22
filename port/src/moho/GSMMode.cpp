#include "GSMConnection.h"

namespace Moho {
unsigned GSMConnection::Mode() const {
    std::lock_guard lock(mMutex);
    return mLobby?mLobby->mode:0;
}

void GSMConnection::SetMode(unsigned requested,bool platform) {
    std::lock_guard lock(mMutex);
    const unsigned previous=mLobby?mLobby->mode:0;
    // In an active phase a different request is ignored entirely. Repeating
    // the current mode still checks whether the platform is available.
    if (mPhase && requested!=previous) return;
    const unsigned mode=platform?requested:0;
    if (previous==mode) return;
    auto changed=mLobby?std::make_shared<Lobby>(*mLobby):std::make_shared<Lobby>();
    changed->mode=mode;
    mLobby=std::move(changed);
}
} // namespace Moho
