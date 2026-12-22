#include "SessionExit.h"

namespace Moho {
std::uint16_t SessionExit::Request(int reason,bool immediate) {
    std::lock_guard lock(mRequests);
    ++mSequence;
    mPending=true;
    mReason=reason;
    if (immediate) Apply();
    return mSequence;
}

void SessionExit::Apply() {
    int reason;
    std::uint16_t sequence;
    {
        std::lock_guard lock(mRequests);
        sequence=mSequence;
        reason=mReason;
        mPending=false;
        mReason=0;
    }
    std::unique_lock lock(mDispatch);
    mPhase.RequestExit();
    if (disconnect) disconnect();
    if (close) close(true);
    if (reset) reset();
    if (reason && reason!=2 && mHandler) {
        auto notify=mHandler;
        lock.unlock();
        notify(reason);
        lock.lock();
    }
    mDone=sequence;
}

void SessionExit::Subscribe(Handler handler) {
    std::lock_guard lock(mDispatch);
    mHandler=handler;
}
void SessionExit::Unsubscribe(Handler handler) {
    std::lock_guard lock(mDispatch);
    if (mHandler==handler) mHandler=nullptr;
}
} // namespace Moho
