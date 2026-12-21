#pragma once
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace Moho {

enum class BackgroundStatus { Pending, Paused, Running, Aborted, Completed };
struct SBackgroundTaskState;

class XBackgroundTaskAborted : public std::exception {}; // 0x414cf0 .. 0x414d30

// The callback receives this control by reference. Calls without a
// controlling task have a null state, checked at 0x414b95.
class CBackgroundTaskControl {
public:
    SBackgroundTaskState* mState = nullptr;
    void Checkpoint(); // 0x414b70
};

struct SBackgroundTaskState {
    using Work = std::function<bool(CBackgroundTaskControl&)>;
    using SetThreadColor = void (*)(std::uint32_t);

    SBackgroundTaskState(const char* name, Work work, SetThreadColor color); // 0x414a70
    mutable std::mutex mMutex;
    std::string mName;                                // x86 +0x08
    Work mWork;                                       // +0x28
    BackgroundStatus mStatus = BackgroundStatus::Pending; // +0x48
    float mProgress = 0;                              // +0x4c
    bool mPause = false;                              // +0x50
    bool mAbort = false;                              // +0x51
    std::condition_variable mWake;                    // +0x54
    bool mDetached = false;                           // +0x78
    SetThreadColor mSetColor;                         // profiler integration
};

class CBackgroundTask {
public:
    CBackgroundTask(const char* name, SBackgroundTaskState::Work work,
                    SBackgroundTaskState::SetThreadColor color = nullptr);
    CBackgroundTask(const CBackgroundTask&) = delete;
    CBackgroundTask& operator=(const CBackgroundTask&) = delete;
    ~CBackgroundTask(); // 0x414d50

    void Start();        // 0x414f20, also resumes a paused worker
    void Pause();        // 0x415060
    void Abort();        // 0x415110
    void StartAndWait(); // 0x415200
    BackgroundStatus Status() const;

private:
    static void Run(std::shared_ptr<SBackgroundTaskState> state); // 0x415240
    std::shared_ptr<SBackgroundTaskState> mState;
    std::thread mThread;
};

} // namespace Moho
