#include "BackgroundTask.h"
#include "TimeBar.h"
#include "gpg/Log.h"
#include "gpg/Win32.h"
#include <utility>

namespace Moho {

SBackgroundTaskState::SBackgroundTaskState(const char* name, Work work, SetThreadColor color)
    : mName(name), mWork(std::move(work)), mSetColor(color) {}

CBackgroundTask::CBackgroundTask(const char* name, SBackgroundTaskState::Work work,
                                 SBackgroundTaskState::SetThreadColor color)
    : mState(std::make_shared<SBackgroundTaskState>(name, std::move(work), color)) {}

void CBackgroundTaskControl::Checkpoint() {
    if (!mState) return;
    auto& s = *mState;
    std::unique_lock lock(s.mMutex);
    s.mProgress = 0;
    for (;;) {
        if (s.mAbort) throw XBackgroundTaskAborted();
        if (!s.mPause) break;
        if (s.mStatus != BackgroundStatus::Paused) {
            gpg::LOG_Printf("Background task \"%s\" paused.", s.mName.c_str());
            s.mStatus = BackgroundStatus::Paused;
        }
        s.mWake.wait(lock);
    }
    if (s.mStatus != BackgroundStatus::Running) {
        gpg::LOG_Printf("Background task \"%s\" resumed.", s.mName.c_str());
        s.mStatus = BackgroundStatus::Running;
    }
}

CBackgroundTask::~CBackgroundTask() {
    auto& s = *mState;
    {
        std::lock_guard lock(s.mMutex);
        if (s.mStatus == BackgroundStatus::Paused || s.mStatus == BackgroundStatus::Running) {
            s.mAbort = true;
            s.mWake.notify_all();
            s.mDetached = true;
        }
    }
    // 0x414d50 leaves a live worker to dispose of the state at 0x41539b.
    // The worker's reference keeps the callback and condition alive.
    if (mThread.joinable()) mThread.detach();
}

void CBackgroundTask::Start() {
    auto& s = *mState;
    std::lock_guard lock(s.mMutex);
    s.mPause = false;
    if (s.mStatus == BackgroundStatus::Pending) {
        gpg::LOG_Printf("Starting background task \"%s\"", s.mName.c_str());
        s.mStatus = BackgroundStatus::Running;
        mThread = std::thread(&Run, mState);
    } else if (s.mStatus == BackgroundStatus::Paused) {
        gpg::LOG_Printf("Resuming background task \"%s\"", s.mName.c_str());
        s.mStatus = BackgroundStatus::Running;
        s.mWake.notify_all();
    }
}

void CBackgroundTask::Pause() {
    auto& s = *mState;
    std::lock_guard lock(s.mMutex);
    if (!s.mPause) {
        gpg::LOG_Printf("Pausing background task \"%s\"", s.mName.c_str());
        s.mPause = true;
    }
}

void CBackgroundTask::Abort() {
    auto& s = *mState;
    std::lock_guard lock(s.mMutex);
    if (s.mAbort) return;
    gpg::LOG_Printf("Aborting background task \"%s\"", s.mName.c_str());
    s.mAbort = true;
    if (s.mStatus == BackgroundStatus::Paused) {
        s.mWake.notify_all();
    } else if (s.mStatus == BackgroundStatus::Pending || s.mStatus == BackgroundStatus::Completed) {
        gpg::LOG_Printf("Background task \"%s\" aborted.", s.mName.c_str());
        s.mStatus = BackgroundStatus::Aborted;
    }
}

void CBackgroundTask::StartAndWait() {
    Start();
    if (mThread.joinable()) mThread.join();
}

BackgroundStatus CBackgroundTask::Status() const {
    std::lock_guard lock(mState->mMutex);
    return mState->mStatus;
}

void CBackgroundTask::Run(std::shared_ptr<SBackgroundTaskState> state) {
    {
        std::lock_guard lock(state->mMutex);
        gpg::NameCurrentThread(state->mName.c_str());
        // The executable stores the color at +0x0c of the calling thread's
        // profiler record (0x518ce0) before logging its first message.
        if (state->mSetColor) state->mSetColor(0xff440044u);
        else TimeBar::SetThreadColor(0xff440044u);
        gpg::LOG_Printf("Background task \"%s\" running.", state->mName.c_str());
    }

    BackgroundStatus result = BackgroundStatus::Completed;
    try {
        CBackgroundTaskControl control{state.get()};
        state->mWork(control); // 0x415430. Both Boolean results mean completed.
    } catch (const XBackgroundTaskAborted&) {
        result = BackgroundStatus::Aborted;
    }
    std::lock_guard lock(state->mMutex);
    state->mStatus = result;
}

} // namespace Moho
