#include "DiskWatchListener.h"
#include "Path.h"

namespace Moho {

void CDiskWatchHost::Attach(CDiskWatchListener& listener) {
    std::lock_guard guard(mMutex);
    listener.MoveToTailOf(&mListeners);
    listener.mOwner = this;
}
void CDiskWatchHost::Detach(CDiskWatchListener& listener) {
    std::lock_guard guard(mMutex);
    listener.Unlink();
    listener.mOwner = nullptr;
}
CDiskWatchHost::~CDiskWatchHost() {
    while (!mListeners.Empty()) Detach(*static_cast<CDiskWatchListener*>(mListeners.mNext));
}
void CDiskWatchHost::Notify(const SDiskWatchEvent& event) {
    std::lock_guard guard(mMutex);
    if (mListeners.Empty()) return;
    // 0x47fe90 moves the original observers into a temporary list. Restore
    // each one before dispatch so callbacks can add or remove listeners.
    gpg::DListNode pending;
    pending.mPrev = mListeners.mPrev;
    pending.mNext = mListeners.mNext;
    pending.mPrev->mNext = pending.mNext->mPrev = &pending;
    mListeners.mPrev = mListeners.mNext = &mListeners;
    try {
        while (!pending.Empty()) {
            auto* listener = static_cast<CDiskWatchListener*>(pending.mNext);
            listener->MoveToTailOf(&mListeners);
            listener->Notify(event);
        }
    } catch (...) {
        while (!pending.Empty()) pending.mNext->MoveToTailOf(&mListeners);
        throw;
    }
}

CDiskWatchListener::CDiskWatchListener(CDiskWatchHost* host, const char* masks) {
    if (masks && *masks) {
        mPatterns.emplace_back(masks);
        if (host) host->Attach(*this);
    }
}
CDiskWatchListener::~CDiskWatchListener() {
    if (mOwner) mOwner->Detach(*this);
    Unlink();
}
bool CDiskWatchListener::Matches(const SDiskWatchEvent& event) const {
    if (mPatterns.empty()) return true;
    for (const auto& mask : mPatterns)
        if (PATH_MatchesAny(event.path.c_str(),mask.c_str())) return true;
    return false;
}
void CDiskWatchListener::Notify(const SDiskWatchEvent& event) {
    if (Matches(event)) OnDiskEvent(event);
}
void CDiskWatchListener::OnDiskEvent(const SDiskWatchEvent& event) {
    mPending.push_back(event);                                                // 0x47fd40
}
std::vector<SDiskWatchEvent> CDiskWatchListener::TakeEvents() {
    std::unique_lock<std::recursive_mutex> guard;
    if (mOwner) guard = std::unique_lock(mOwner->mMutex);
    std::vector<SDiskWatchEvent> result;
    mPending.swap(result);                                                    // 0x482010
    return result;
}
bool CDiskWatchListener::HasEvents() const {
    std::unique_lock<std::recursive_mutex> guard;
    if (mOwner) guard = std::unique_lock(mOwner->mMutex);
    return !mPending.empty();
}
} // namespace Moho
