#include "gpg/TimedMutex.h"
#include <chrono>

namespace gpg::detail {

bool AutoResetEvent::Wait(std::uint32_t milliseconds) {
    std::unique_lock lock(mMutex);
    auto ready = [this] { return mSignaled; };
    if (milliseconds == 0xffffffffu)
        mCondition.wait(lock, ready);
    else if (!mCondition.wait_for(lock, std::chrono::milliseconds(milliseconds), ready))
        return false;
    mSignaled = false;
    return true;
}

void AutoResetEvent::Signal() {
    std::lock_guard lock(mMutex);
    mSignaled = true;
    mCondition.notify_one();
}

} // namespace gpg::detail
