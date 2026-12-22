#include "LeaderboardUpdater.h"
#include <utility>

namespace Moho {
LeaderboardUpdater::LeaderboardUpdater(Services services)
    : AsyncThreadedNetworkCall(std::move(services)) {}

LeaderboardUpdater::~LeaderboardUpdater() { Stop(); }

void LeaderboardUpdater::Reset() {
    // Stop joins a pending task, whose last callback also uses mMutex.
    Stop();
    std::lock_guard lock(mMutex);
    mStatus=Status::Idle;
}

bool LeaderboardUpdater::Running() const {
    std::lock_guard lock(mMutex);
    return Current()==Status::Running;
}

bool LeaderboardUpdater::Complete() const {
    std::lock_guard lock(mMutex);
    return Current()==Status::Complete;
}

void LeaderboardUpdater::Execute() {
    std::lock_guard lock(mMutex);
    mInterval=100;
}

void LeaderboardUpdater::Poll() {
    std::lock_guard lock(mMutex);
    mStatus=Status::Complete;
}

void LeaderboardUpdater::Cancelled() {
    std::lock_guard lock(mMutex);
}

void LeaderboardUpdater::NameThread() { SetThreadName("LeaderboardUpdater"); }
} // namespace Moho