#include "SteamConnectionMonitor.h"
#include <utility>

namespace Moho {
SteamConnectionMonitor::SteamConnectionMonitor(Services provider)
    :AsyncThreadedNetworkCall(std::move(provider.worker)),mProvider(std::move(provider)) {}
SteamConnectionMonitor::~SteamConnectionMonitor() { Stop(); }
void SteamConnectionMonitor::NameThread() { SetThreadName("SteamConnectionMonitor"); }
void SteamConnectionMonitor::Execute() {
    std::lock_guard lock(mMutex);
    mInterval=1000;
}
void SteamConnectionMonitor::Poll() {
    if (mProvider.runCallbacks) mProvider.runCallbacks();
    std::lock_guard lock(mMutex);
    if (!mProvider.connected || !mProvider.localUser) return;
    // These transitions check only the account number, even when the upper
    // half of the platform ID contains a universe and account type.
    if (!mProvider.connected()) {
        if (mProvider.initialize && mProvider.initialize() &&
            std::uint32_t(mProvider.localUser()) && mProvider.onConnected)
            mProvider.onConnected();
    } else if (!std::uint32_t(mProvider.localUser()) && mProvider.onDisconnected) {
        mProvider.onDisconnected();
    }
}
} // namespace Moho
