#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>

namespace Moho {

// Each dispatcher targets an engine thread which registered itself. Its
// alertable waits run the queued callbacks. The three calls to 0x417b00 all
// target the main thread through the default (zero) ID.
class ThreadDispatcher {
public:
    void RegisterCurrentThread();                    // 0x417a30
    bool IsCurrentThread() const;                    // 0x417a40
    std::uint32_t ThreadId() const;                  // 0x417a60
    bool Post(std::function<void()> work, std::uint32_t id = 0) const; // 0x417b00

private:
    mutable std::mutex mMutex;
    std::uint32_t mId = 0;
    std::shared_ptr<void> mTarget;
};

ThreadDispatcher& MainThreadDispatcher();            // 0x18ca464

} // namespace Moho
