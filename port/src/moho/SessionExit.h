#pragma once
#include "SessionPhase.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>

struct GSMGameData;
namespace Moho {
class GSMConnection;

// The shell keeps one outstanding request. Later requests replace the reason
// and advance a 16-bit sequence, even before the previous one is processed.
class SessionExit {
public:
    using Handler=void(*)(int);
    using GameHandler=void(*)(const GSMGameData&);
    explicit SessionExit(SessionPhase& phase) : mPhase(phase) {}

    std::uint16_t Request(int reason=7,bool immediate=false);                  // 0xaf0070, 0xaf0080
    bool Pending() const { return mPending.load(); }                          // 0xaef1dc
    void Apply();                                                             // 0xaf0120
    std::uint16_t Done() const { return mDone.load(); }                        // 0xaf0250
    void Subscribe(Handler);                                                  // 0xaf03d0
    void Unsubscribe(Handler);                                                // 0xaf0410
    void SubscribeGame(GameHandler);                                          // 0xaf0580
    void UnsubscribeGame(GameHandler);                                        // 0xaf05c0
    GameHandler GameCallback() const;                                         // 0x18f2098

    // Installs weak links so a previous session cannot keep a lobby alive.
    void Bind(const std::shared_ptr<GSMConnection>&);

    // Borrowed from the platform session. Disconnect is present only while
    // the manager is attached. Reset releases the platform state.
    std::function<void()> disconnect;                                          // 0xad6d80
    std::function<void(bool)> close;                                          // 0xaea910
    std::function<void()> reset;                                              // 0xaea9c0
private:
    SessionPhase& mPhase;
    std::recursive_mutex mRequests;
    mutable std::recursive_mutex mDispatch;
    Handler mHandler=nullptr;
    int mReason=0;
    std::atomic<bool> mPending{false};
    std::atomic<std::uint16_t> mDone{0};
    std::uint16_t mSequence=0;
    GameHandler mGameHandler=nullptr;
};
} // namespace Moho
