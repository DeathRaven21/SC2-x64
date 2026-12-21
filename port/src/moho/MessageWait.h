#pragma once
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <vector>
#include <windows.h>

namespace Moho {

struct AffinityCalls {
    decltype(&GetProcessAffinityMask) query = GetProcessAffinityMask;
    decltype(&SetThreadAffinityMask) set = SetThreadAffinityMask;
};

// 0x4184a0 selects one end of the calling process's available processor mask.
void PinCurrentThread(bool lowest, AffinityCalls calls = {});

struct MessageWaitCalls {
    decltype(&CreateEventW) create = CreateEventW;
    decltype(&CloseHandle) close = CloseHandle;
    decltype(&SetEvent) signal = SetEvent;
    decltype(&MsgWaitForMultipleObjectsEx) wait = MsgWaitForMultipleObjectsEx;
};

// The main loop at 0x5233ca waits for queued callbacks, input or a signaled
// handle. Only the auto-reset event at the front of the array belongs to us.
class MessageWaitSet {
public:
    explicit MessageWaitSet(MessageWaitCalls calls = {}); // 0x418530
    ~MessageWaitSet();                                     // 0x418650
    void Add(HANDLE handle);                               // 0x418730
    void Remove(HANDLE handle);                            // 0x4188a0
    void Wait(DWORD milliseconds);                         // 0x4189c0

private:
    void Change(HANDLE handle, bool add);

    std::mutex mMutex;
    std::vector<HANDLE> mHandles;                         // x86 +0x08
    std::uint32_t mWaiting = 0;                           // +0x18
    std::condition_variable mWaitEnded;                    // +0x1c
    std::uint32_t mChanging = 0;                          // +0x40
    std::condition_variable mChangesEnded;                 // +0x44
    MessageWaitCalls mCalls;
};

} // namespace Moho
